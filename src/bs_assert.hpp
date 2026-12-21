#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

namespace bs_assert_detail
{

[[noreturn]] inline void fail(std::string_view message)
{
   throw std::logic_error(std::string{message});
}

} // namespace bs_assert_detail

// Throws std::logic_error when the condition is false, even in release builds.
inline void bs_assert(bool condition, std::string_view message = "Assertion failed")
{
   if (not condition)
   {
      bs_assert_detail::fail(message);
   }
}
