#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "xdyn/c_api/xdyn.h"
#include "xdyn/core/AssetPath.hpp"
#include "xdyn/core/unit_tests/test_data.hpp"

namespace {
struct Received {
    xdyn_severity severity;
    xdyn_status status;
    std::string message;
    std::string hint;
};

void collect(const xdyn_diagnostic* d, void* ctx)
{
    static_cast<std::vector<Received>*>(ctx)->push_back(
        {d->severity, d->status, d->message, d->hint});
}

struct FallingBall {
    std::string yaml = test_data::path("tutorials/tutorial_01_falling_ball.yml");
    const char* yamls[1] = {yaml.c_str()};
    xdyn_run_options options{};

    FallingBall()
    {
        options.yaml_filenames = yamls;
        options.yaml_count = 1;
        options.dt = 0.1;
        options.tend = 0.2;
    }
};
}  // namespace

// A run sets the process-wide assets root, which the next test must not inherit.
class c_api : public testing::Test {
protected:
    void TearDown() override
    {
        xdyn::set_assets_root("");
    }
};

TEST_F(c_api, a_run_returns_ok_and_reports_no_error)
{
    FallingBall ball;
    std::vector<Received> received;
    EXPECT_EQ(XDYN_OK, xdyn_run(&ball.options, collect, &received));
    for (const auto& r : received)
        EXPECT_NE(XDYN_ERROR, r.severity) << r.message;
}

TEST_F(c_api, an_input_error_reaches_the_callback_and_is_returned)
{
    xdyn_run_options options{};
    options.tend = NAN;
    std::vector<Received> received;
    EXPECT_EQ(XDYN_INVALID_INPUT, xdyn_run(&options, collect, &received));
    ASSERT_EQ(1U, received.size());
    EXPECT_EQ(XDYN_ERROR, received[0].severity);
    EXPECT_EQ(XDYN_INVALID_INPUT, received[0].status);
}

TEST_F(c_api, a_suggestion_arrives_as_the_hint)
{
    FallingBall ball;
    ball.options.solver = "rk5";
    std::vector<Received> received;
    EXPECT_EQ(XDYN_INVALID_INPUT, xdyn_run(&ball.options, collect, &received));
    ASSERT_EQ(1U, received.size());
    EXPECT_FALSE(received[0].hint.empty());
}

TEST_F(c_api, a_null_string_takes_the_default)
{
    FallingBall ball;
    ball.options.solver = nullptr;
    std::vector<Received> received;
    EXPECT_EQ(XDYN_OK, xdyn_run(&ball.options, collect, &received));
}

TEST_F(c_api, without_a_callback_the_error_goes_to_stderr)
{
    xdyn_run_options options{};
    options.tend = NAN;
    testing::internal::CaptureStderr();
    EXPECT_EQ(XDYN_INVALID_INPUT, xdyn_run(&options, nullptr, nullptr));
    EXPECT_FALSE(testing::internal::GetCapturedStderr().empty());
}

TEST_F(c_api, null_options_are_an_input_error)
{
    std::vector<Received> received;
    EXPECT_EQ(XDYN_INVALID_INPUT, xdyn_run(nullptr, collect, &received));
    EXPECT_EQ(1U, received.size());
}
