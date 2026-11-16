/*
 * EkmanUWCurrentTest.cpp
 */

#include "xdyn/current_models/unit_tests/EkmanUWCurrentTest.hpp"

#include <complex>
#include <numbers>
#include <sstream>
#include <vector>

#include <Eigen/Dense>
#include <stb_image_write.h>

#include "xdyn/current_models/EkmanUWCurrentModel.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"

namespace {
// Written here rather than reused from SeabedTest: depending on another fixture's side effect makes
// the suite order-dependent and breaks under --gtest_filter.
std::string write_seabed_image()
{
    const char* path = "ekmantest_seabed.png";
    const unsigned width = 4;
    const unsigned height = 4;
    const unsigned channels = 4;
    std::vector<uint8_t> rgba_image = {
        75, 75, 75, 255, 72, 72, 72, 255, 73, 73, 73, 255, 69, 69, 69, 255,
        74, 74, 74, 255, 68, 68, 68, 255, 64, 64, 64, 255, 62, 62, 62, 255,
        77, 77, 77, 255, 69, 69, 69, 255, 63, 63, 63, 255, 62, 62, 62, 255,
        84, 84, 84, 255, 73, 73, 73, 255, 65, 65, 65, 255, 64, 64, 64, 255,
    };
    stbi_write_png(path, width, height, channels, rgba_image.data(), width * channels);
    return path;
}
}  // namespace

EkmanUWCurrentTest::EkmanUWCurrentTest() : a(ssc::random_data_generator::DataGenerator(149555)) {}

TEST_F(EkmanUWCurrentTest, test_velocity)
{
    Seabed seabed(65.65);
    EkmanUWCurrentModel::Input input{seabed};
    EkmanUWCurrentModel model(input);
    const Eigen::Vector3d point1(1.8, 13.2, 1.5);
    model.get_UWCurrent(point1, 0, 5.5);
    const Eigen::Vector3d point2(-5, -11.1, 8);
    model.get_UWCurrent(point2, 1, -2);
}

TEST_F(EkmanUWCurrentTest, can_read_a_seabed_from_an_image)
{
    const std::string seabed_file = write_seabed_image();
    const std::string yaml_input = "{seabed file: " + seabed_file +
                                   ","
                                   " latitude: { value: 47, unit: rad },"
                                   " top layer thickness: { value: 10, unit: m },"
                                   " bottom layer thickness: { value: 20, unit: m },"
                                   " current velocity: { value: 1, unit: m/s },"
                                   " current orientation: { value: 30, unit: deg },"
                                   " U10: { value: 1, unit: m/s },"
                                   " wind orientation: { value: 20, unit: deg }}";
    EkmanUWCurrentModel model(EkmanUWCurrentModel::parse(yaml_input));
    const Eigen::Vector3d point1(3.5, -7, 0.2);
    model.get_UWCurrent(point1, 0, 5.5);
    const Eigen::Vector3d point2(-7, 150, 6);
    model.get_UWCurrent(point2, 0, 5.5);
}

TEST_F(EkmanUWCurrentTest, should_throw_if_no_seabed_is_given)
{
    const std::string yaml_input = "{latitude: { value: 47, unit: rad },"
                                   " top layer thickness: { value: 10, unit: m },"
                                   " bottom layer thickness: { value: 20, unit: m },"
                                   " current velocity: { value: 1, unit: m/s },"
                                   " current orientation: { value: 30, unit: deg },"
                                   " U10: { value: 1, unit: m/s },"
                                   " wind orientation: { value: 20, unit: deg }}";
    ASSERT_THROW(EkmanUWCurrentModel::parse(yaml_input), InvalidInputException);
}

namespace {
EkmanUWCurrentModel with_wind_orientation(
    const std::string& seabed_file,
    const double wind_orientation_deg,
    const double D_s)
{
    std::ostringstream ss;
    ss << "{seabed file: " << seabed_file << ","
       << " latitude: { value: 47, unit: deg },"
       << " top layer thickness: { value: " << D_s << ", unit: m },"
       << " bottom layer thickness: { value: 1, unit: m },"
       << " current velocity: { value: 0, unit: m/s },"
       << " current orientation: { value: 0, unit: deg },"
       << " U10: { value: 10, unit: m/s },"
       << " wind orientation: { value: " << wind_orientation_deg << ", unit: deg }}";
    return EkmanUWCurrentModel(EkmanUWCurrentModel::parse(ss.str()));
}

std::complex<double> W(const EkmanUWCurrentModel& model, const double depth)
{
    const Eigen::Vector3d c = model.get_UWCurrent(Eigen::Vector3d(0, 0, depth), 0, 0);
    return std::complex<double>(c(0), c(1));
}
}  // namespace

TEST_F(EkmanUWCurrentTest, rotating_the_wind_preserves_the_current_magnitude)
{
    const std::string seabed_file = write_seabed_image();
    const double D_s = 40.0;
    for (int k = 1; k < 24; k += 2) {
        const double z = k;
        const double reference = std::abs(W(with_wind_orientation(seabed_file, 0.0, D_s), z));
        for (const double angle : {20.0, 45.0, 90.0, 180.0, 270.0}) {
            const EkmanUWCurrentModel model = with_wind_orientation(seabed_file, angle, D_s);
            ASSERT_NEAR(std::abs(W(model, z)), reference, 1e-9 * reference);
        }
    }
}

TEST_F(EkmanUWCurrentTest, surface_current_has_the_ekman_magnitude)
{
    const std::string seabed_file = write_seabed_image();
    const double D_s = 40.0;
    const EkmanUWCurrentModel model = with_wind_orientation(seabed_file, 0.0, D_s);

    const double U10 = 10;
    const double tau = (0.79e-3 + 0.08e-3 * U10) * 1.225 * U10 * U10;
    const double f = 2 * 7.2921e-5 * std::sin(47 * std::numbers::pi / 180);
    const double V0 = std::sqrt(2) * std::numbers::pi * tau / (1026 * f * D_s);
    ASSERT_NEAR(V0, std::abs(W(model, 1e-6)), 1e-6 * V0);
}
