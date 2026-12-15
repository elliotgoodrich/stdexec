// Type erasure: distinct senders erased into one exec::any_sender type, the way
// a library hides its senders behind a stable interface.
#include <exec/any_sender_of.hpp>
#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

#include <exception>
#include <utility>

namespace ex = STDEXEC;

using int_sender = exec::any_sender<
  exec::any_receiver<ex::completion_signatures<ex::set_value_t(int),
                                               ex::set_error_t(std::exception_ptr),
                                               ex::set_stopped_t()>,
                     exec::queries<ex::inplace_stop_token(ex::get_stop_token_t) noexcept>>>;

template <int I>
auto make(exec::static_thread_pool::scheduler sched) -> int_sender
{
  return ex::schedule(sched) | ex::then([] { return I; });
}

template <int... Is>
auto sum(exec::static_thread_pool::scheduler sched, std::integer_sequence<int, Is...>) -> int
{
  return (std::get<0>(ex::sync_wait(make<Is>(sched)).value()) + ...);
}

int main()
{
  exec::static_thread_pool pool{2};
  return sum(pool.get_scheduler(), std::make_integer_sequence<int, 16>()) == 120 ? 0 : 1;
}
