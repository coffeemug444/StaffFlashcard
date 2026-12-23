#include "game/holdGesture.hpp"

#include <doctest/doctest.h>

using namespace std::chrono_literals;

TEST_CASE("a hold completes once after a second and must then be released")
{
   HoldGesture gesture;
   const HoldGesture::TimePoint start{};
   CHECK_FALSE(gesture.update(true, start));
   CHECK_FALSE(gesture.update(true, start + 500ms));
   CHECK(gesture.progress() == doctest::Approx(0.5));
   CHECK_FALSE(gesture.update(false, start + 600ms)); // a short dropout
   CHECK_FALSE(gesture.update(true, start + 700ms));
   CHECK(gesture.update(true, start + 1s));
   CHECK(gesture.needsRelease());

   CHECK_FALSE(gesture.update(true, start + 3s));
   CHECK(gesture.progress() == 0.f);
   CHECK_FALSE(gesture.update(false, start + 3100ms));
   CHECK(gesture.needsRelease());
   CHECK_FALSE(gesture.update(false, start + 3300ms));
   CHECK_FALSE(gesture.needsRelease());

   CHECK_FALSE(gesture.update(true, start + 4s));
   CHECK(gesture.update(true, start + 5s));
}

TEST_CASE("repeated short sounds are not a hold")
{
   HoldGesture gesture;
   HoldGesture::TimePoint now{};
   for (int i = 0; i < 10; ++i)
   {
      CHECK_FALSE(gesture.update(true, now));
      now += 700ms;
      CHECK_FALSE(gesture.update(true, now));
      now += 10ms;
      CHECK_FALSE(gesture.update(false, now));
      now += 250ms;
      CHECK_FALSE(gesture.update(false, now));
   }
}
