// Fire-and-forget work: ex::spawn of distinct sender chains into a
// counting_scope, the way a server starts each request's work.
#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

#include <atomic>
#include <exception>
#include <utility>

namespace ex = STDEXEC;

template <int I>
void start(ex::counting_scope&                 scope,
           exec::static_thread_pool::scheduler sched,
           std::atomic<int>&                   total)
{
  ex::spawn(ex::schedule(sched) | ex::then([&total] { total += I; })
              | ex::upon_error([](std::exception_ptr) noexcept {})
              | ex::upon_stopped([]() noexcept {}),
            scope.get_token());
}

template <int... Is>
void start_all(ex::counting_scope&                 scope,
               exec::static_thread_pool::scheduler sched,
               std::atomic<int>&                   total,
               std::integer_sequence<int, Is...>)
{
  (start<Is>(scope, sched, total), ...);
}

int main()
{
  exec::static_thread_pool pool{2};
  ex::counting_scope       scope;
  std::atomic<int>         total{0};
  start_all(scope, pool.get_scheduler(), total, std::make_integer_sequence<int, 16>());
  ex::sync_wait(scope.join());
  return total == 120 ? 0 : 1;
}
