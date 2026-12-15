// Coroutines: exec::task, started on a thread pool, awaiting distinct senders
// and type-erased senders.
#include <exec/any_sender_of.hpp>
#include <exec/static_thread_pool.hpp>
#include <exec/task.hpp>
#include <stdexec/execution.hpp>

#include <exception>
#include <utility>

namespace ex = STDEXEC;

using int_sender = exec::any_sender<
  exec::any_receiver<ex::completion_signatures<ex::set_value_t(int),
                                               ex::set_error_t(std::exception_ptr),
                                               ex::set_stopped_t()>,
                     exec::queries<ex::inplace_stop_token(ex::get_stop_token_t) noexcept>>>;

int_sender erased(int i);

template <int I>
auto step(exec::static_thread_pool::scheduler sched) -> exec::task<int>
{
  int a = co_await (ex::schedule(sched) | ex::then([] { return I; }));
  int b = co_await erased(I);
  co_return a + b;
}

template <int... Is>
auto all(exec::static_thread_pool::scheduler sched, std::integer_sequence<int, Is...>)
  -> exec::task<int>
{
  co_return (co_await step<Is>(sched) + ...);
}

int_sender erased(int i)
{
  return ex::just(i);
}

int main()
{
  exec::static_thread_pool pool{2};
  auto                     sched = pool.get_scheduler();
  auto [r] =
    ex::sync_wait(ex::starts_on(sched, all(sched, std::make_integer_sequence<int, 16>()))).value();
  return r == 240 ? 0 : 1;
}
