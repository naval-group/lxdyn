#include "xdyn/simulator_api/unit_tests/SimTest.hpp"

#include <cmath>
#include <fstream>

#include <boost/algorithm/string.hpp>

#include "ssc/data_source.hpp"
#include "ssc/solver/solve.hpp"
#include "ssc/solver/steppers.hpp"

#include "xdyn/core/Sim.hpp"
#include "xdyn/core/unit_tests/test_data.hpp"
#include "xdyn/exceptions/InternalErrorException.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/mesh/stl_reader.hpp"
#include "xdyn/observers/EverythingObserver.hpp"
#include "xdyn/observers/ListOfObservers.hpp"
#include "xdyn/observers/SimObserver.hpp"
#include "xdyn/simulator_api/build_controllers.hpp"
#include "xdyn/simulator_api/simulator_api.hpp"
#include "xdyn/simulator_api/unit_tests/MapObserverTest.hpp"
#include "xdyn/simulator_api/unit_tests/sim_with_mesh.hpp"
#include "xdyn/wave_models/SurfaceElevationFromWaves.hpp"
#include "xdyn/yaml_parser/SimulatorYamlParser.hpp"
#include "xdyn/yaml_parser/check_input_yaml.hpp"
#include "xdyn/yaml_parser/parse_output.hpp"
#define PI M_PI

constexpr double EPS = 1E-10;
#define SQUARE(x) ((x) * (x))
const double DEG = atan(1.) / 45.;

template <typename StepperType>
std::vector<Res>
simulate(Sim& sys, const YamlSimulatorInput& input, ssc::solver::Scheduler& scheduler)
{
    EverythingObserver observer;
    const double tstart = scheduler.get_time();
    const auto controllers =
        get_initialized_controllers(tstart, input.controllers, input.commands, scheduler, sys);
    ssc::solver::quicksolve<StepperType>(sys, scheduler, observer, controllers);
    auto ret = observer.get_res();
    return ret;
}

template <typename StepperType>
std::vector<Res> simulate(const std::string& yaml, ssc::solver::Scheduler& scheduler)
{
    const YamlSimulatorInput input = check_input_yaml(SimulatorYamlParser(yaml).parse());
    const double tstart = scheduler.get_time();
    Sim sys = get_system(yaml, tstart);
    return simulate<StepperType>(sys, input, scheduler);
}

template <typename StepperType>
std::vector<Res>
simulate(const std::string& yaml, const std::string& mesh, ssc::solver::Scheduler& scheduler)
{
    const YamlSimulatorInput input = check_input_yaml(SimulatorYamlParser(yaml).parse());
    const double tstart = scheduler.get_time();
    Sim sys = sim_with_mesh(yaml, mesh, tstart);
    return simulate<StepperType>(sys, input, scheduler);
}

template <typename StepperType>
std::vector<Res> simulate(
    const std::string& yaml,
    const std::string& mesh,
    ssc::solver::Scheduler& scheduler,
    ssc::data_source::DataSource& commands)
{
    const YamlSimulatorInput input = check_input_yaml(SimulatorYamlParser(yaml).parse());
    const double tstart = scheduler.get_time();
    Sim sys = sim_with_mesh(yaml, mesh, tstart, commands);
    return simulate<StepperType>(sys, input, scheduler);
}

template <typename StepperType>
std::vector<Res> simulate(
    const std::string& yaml,
    const std::map<std::string, VectorOfVectorOfPoints>& meshes,
    ssc::solver::Scheduler& scheduler)
{
    const YamlSimulatorInput input = check_input_yaml(SimulatorYamlParser(yaml).parse());
    const double tstart = scheduler.get_time();
    Sim sys = get_system(SimulatorYamlParser(yaml).parse(), meshes, tstart);
    return simulate<StepperType>(sys, input, scheduler);
}

template <typename StepperType>
std::vector<Res> simulate(const YamlSimulatorInput& input, ssc::solver::Scheduler& scheduler)
{
    const double tstart = scheduler.get_time();
    Sim sys = get_system(input, tstart);
    return simulate<StepperType>(sys, input, scheduler);
}

template <typename StepperType>
std::vector<Res> simulate(
    const YamlSimulatorInput& input,
    const std::map<std::string, VectorOfVectorOfPoints>& meshes,
    ssc::solver::Scheduler& scheduler)
{
    const double tstart = scheduler.get_time();
    Sim sys = get_system(input, meshes, tstart);
    return simulate<StepperType>(sys, input, scheduler);
}

template <typename StepperType>
std::vector<Res> simulate(
    const YamlSimulatorInput& input,
    const VectorOfVectorOfPoints& mesh,
    ssc::solver::Scheduler& scheduler)
{
    std::map<std::string, VectorOfVectorOfPoints> meshes;
    meshes[input.bodies.front().name] = mesh;
    return simulate<StepperType>(input, meshes, scheduler);
}

template <typename StepperType>
std::vector<Res> simulate(
    const YamlSimulatorInput& input,
    const VectorOfVectorOfPoints& mesh,
    ssc::solver::Scheduler& scheduler,
    ssc::data_source::DataSource& commands)
{
    const double tstart = scheduler.get_time();
    Sim sys = sim_with_mesh(input, mesh, tstart, commands);
    SimObserver observer;
    const auto controllers =
        get_initialized_controllers(tstart, input.controllers, input.commands, scheduler, sys);
    ssc::solver::quicksolve<StepperType>(sys, scheduler, observer, controllers);
    return observer.get();
}

static const VectorOfVectorOfPoints& shared_test_ship_stl()
{
    static const VectorOfVectorOfPoints ret = read_stl(test_data::read("tutorials/test_ship.stl"));
    return ret;
}

namespace {
ConstBodyStateView body0(const Res& r)
{
    return ConstBodyStateView(r.x, 0);
}
}  // namespace

SimTest::SimTest()
    : a(ssc::random_data_generator::DataGenerator(42222)), test_ship_stl(shared_test_ship_stl())
{
}

TEST_F(SimTest, can_simulate_falling_ball)
{
    const size_t N = 10;
    ssc::solver::Scheduler scheduler(0, N, 1);
    const auto res = simulate<ssc::solver::EulerStepper>(
        test_data::read("tutorials/tutorial_01_falling_ball.yml"),
        scheduler);
    ASSERT_EQ(N + 1, res.size());
    const double g = 9.81;
    for (size_t i = 0; i < N + 1; ++i) {
        const double t = (double)i;
        ASSERT_EQ(13, res.at(i).x.size()) << "Time step: i=" << i;
        ASSERT_DOUBLE_EQ(t, res.at(i).t) << "Time step: i=" << i;
        ASSERT_NEAR(4 + 1. * t, body0(res.at(i)).x(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(8, body0(res.at(i)).y(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(12 + g * t * (t - 1) / 2., body0(res.at(i)).z(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(1, body0(res.at(i)).u(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).v(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(g * t, body0(res.at(i)).w(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).p(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).q(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).r(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(1, body0(res.at(i)).qr(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qi(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qj(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qk(), EPS) << "Time step: i=" << i;
    }
}

TEST_F(SimTest, LONG_can_simulate_oscillating_cube)
{
    const double dt = 1E-1;
    const double tend = 10;
    ssc::solver::Scheduler scheduler(0, tend, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("tutorials/oscillating_cube_test.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler);

    const double g = 9.81;
    const double rho = 1026;
    const double L = 1;
    const double m = 1e3;
    const double omega = L * sqrt(rho * g / m);
    const double A = m / (rho * L * L) * (1 - rho * L * L * L / (2 * m));
    const double z0 = L / 2;
    const double eps = 1E-3;
    const size_t N = (size_t)(floor(tend / dt + 0.5)) + 1;
    ASSERT_EQ(N, res.size());
    for (size_t i = 0; i < N; ++i) {
        const double t = (double)i * dt;
        ASSERT_EQ(13, res.at(i).x.size()) << "Time step: i=" << i;
        ASSERT_DOUBLE_EQ(t, res.at(i).t) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).x(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).y(), eps) << "Time step: i=" << i;
        ASSERT_NEAR((z0 - A) * cos(omega * t) + A, body0(res.at(i)).z(), eps)
            << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).u(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).v(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(omega * (A - z0) * sin(omega * t), body0(res.at(i)).w(), eps)
            << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).p(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).q(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).r(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(1, body0(res.at(i)).qr(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qi(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qj(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qk(), EPS) << "Time step: i=" << i;
    }
}

TEST_F(SimTest, LONG_can_simulate_stable_cube)
{
    const double dt = 1E-1;
    const double tend = 10;
    ssc::solver::Scheduler scheduler(0, tend, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("tutorials/stable_cube_test.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler);

    const size_t N = (size_t)(floor(tend / dt + 0.5)) + 1;
    const double rho = 1026;
    const double L = 1;
    const double m = 1e3;
    const double z0 = m / rho - L / 2;
    const double eps = 1E-3;
    ASSERT_EQ(N, res.size());
    for (size_t i = 0; i < N; ++i) {
        const double t = (double)i * dt;
        ASSERT_EQ(13, res.at(i).x.size()) << "Time step: i=" << i;
        ASSERT_DOUBLE_EQ(t, res.at(i).t) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).x(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).y(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(z0, body0(res.at(i)).z(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).u(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).v(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).w(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).p(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).q(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).r(), eps) << "Time step: i=" << i;
        ASSERT_NEAR(1, body0(res.at(i)).qr(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qi(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qj(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).qk(), EPS) << "Time step: i=" << i;
    }
}

TEST_F(SimTest, initial_angle_should_not_change_results_for_falling_ball)
{
    const size_t N = 3;
    auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/tutorial_01_falling_ball.yml")).parse();
    yaml.bodies.front()
        .initial_position_of_body_frame_relative_to_NED_projected_in_NED.angle.theta = 45 * DEG;
    yaml.bodies.front().initial_velocity_of_body_frame_relative_to_NED_projected_in_body.u = 0;
    ssc::solver::Scheduler scheduler(0, N, 1);
    const auto res = simulate<ssc::solver::EulerStepper>(yaml, scheduler);
    ASSERT_EQ(N + 1, res.size());
    const double g = 9.81;
    for (size_t i = 0; i < N + 1; ++i) {
        const double t = (double)i;
        const auto quaternion_norm = SQUARE(body0(res.at(i)).qr()) + SQUARE(body0(res.at(i)).qi()) +
                                     SQUARE(body0(res.at(i)).qj()) + SQUARE(body0(res.at(i)).qk());
        ASSERT_EQ(13, res.at(i).x.size()) << "Time step: i=" << i;
        ASSERT_DOUBLE_EQ(t, res.at(i).t) << "Time step: i=" << i;
        ASSERT_NEAR(4, body0(res.at(i)).x(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(8, body0(res.at(i)).y(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(12 + g * t * (t - 1) / 2., body0(res.at(i)).z(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).p(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).q(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(0, body0(res.at(i)).r(), EPS) << "Time step: i=" << i;
        ASSERT_NEAR(1, quaternion_norm, EPS) << "Time step: i=" << i;
    }
}

TEST_F(SimTest, LONG_hydrostatic_test_on_test_ship)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/tutorial_02_fast_hydrostatic.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 4.79, 0.479);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
    ASSERT_EQ(11, res.size());
    ASSERT_NEAR(0, body0(res[0]).x(), EPS);
    ASSERT_NEAR(0, body0(res[0]).y(), EPS);
    ASSERT_NEAR(-5, body0(res[0]).z(), EPS);

    for (size_t i = 0; i < 5; ++i) {
        ASSERT_NEAR(body0(res[i]).z(), body0(res[10 - i]).z(), 0.1) << " i = " << i;
    }
    ASSERT_NEAR(3.84, body0(res[5]).z(), 1E-2);
    for (size_t i = 0; i < 11; ++i) {
        ASSERT_NEAR(0, fabs(body0(res[i]).x()), 0.2) << " i = " << i;
        ASSERT_NEAR(0, fabs(body0(res[i]).y()), 1E-2) << " i = " << i;
    }
}

TEST_F(SimTest, LONG_exact_hydrostatic_test_on_test_ship)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/tutorial_02_exact_hydrostatic.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 0.1, 0.4);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
}

TEST_F(SimTest, should_throw_if_wave_output_mesh_does_not_exist)
{
    auto input = SimulatorYamlParser(test_data::read("tutorials/tutorial_03_waves.yml")).parse();
    boost::replace_all(
        input.environment[0].yaml,
        "frame of reference: NED",
        "frame of reference: foo");
    const Sim sys = get_system(input, 0);
    ASSERT_THROW(sys.get_waves(a.random<double>()), InternalErrorException);
}

TEST_F(SimTest, can_generate_wave_height_on_mesh)
{
    const Sim sys = get_system(test_data::read("tutorials/tutorial_03_waves.yml"), 0);
    const double t = 9951191801.8523445;
    const ssc::kinematics::PointMatrix w = sys.get_waves(t);

    ASSERT_EQ(10, w.m.cols());
    ASSERT_DOUBLE_EQ(1, (double)w.m(0, 0));
    ASSERT_DOUBLE_EQ(1, (double)w.m(1, 0));
    EXPECT_NEAR(-2.0378067059984941, (double)w.m(2, 0), 1E-5);

    ASSERT_DOUBLE_EQ(2, (double)w.m(0, 1));
    ASSERT_DOUBLE_EQ(1, (double)w.m(1, 1));
    EXPECT_NEAR(-2.0378386276758222, (double)w.m(2, 1), 1E-5);

    ASSERT_DOUBLE_EQ(3, (double)w.m(0, 2));
    ASSERT_DOUBLE_EQ(1, (double)w.m(1, 2));
    EXPECT_NEAR(-2.0378702477809414, (double)w.m(2, 2), 1E-5);

    ASSERT_DOUBLE_EQ(4, (double)w.m(0, 3));
    ASSERT_DOUBLE_EQ(1, (double)w.m(1, 3));
    EXPECT_NEAR(-2.0379014849156922, (double)w.m(2, 3), 1E-5);

    ASSERT_DOUBLE_EQ(5, (double)w.m(0, 4));
    ASSERT_DOUBLE_EQ(1, (double)w.m(1, 4));
    EXPECT_NEAR(-2.0379327524655073, (double)w.m(2, 4), 1E-5);

    ASSERT_DOUBLE_EQ(1, (double)w.m(0, 5));
    ASSERT_DOUBLE_EQ(2, (double)w.m(1, 5));
    EXPECT_NEAR(-2.153434682791282, (double)w.m(2, 5), 1E-5);

    ASSERT_DOUBLE_EQ(2, (double)w.m(0, 6));
    ASSERT_DOUBLE_EQ(2, (double)w.m(1, 6));
    EXPECT_NEAR(-2.1534665123716255, (double)w.m(2, 6), 1E-5);

    ASSERT_DOUBLE_EQ(3, (double)w.m(0, 7));
    ASSERT_DOUBLE_EQ(2, (double)w.m(1, 7));
    EXPECT_NEAR(-2.15349849459108, (double)w.m(2, 7), 1E-5);

    ASSERT_DOUBLE_EQ(4, (double)w.m(0, 8));
    ASSERT_DOUBLE_EQ(2, (double)w.m(1, 8));
    EXPECT_NEAR(-2.1535302409459436, (double)w.m(2, 8), 1E-5);
}

TEST_F(SimTest, can_generate_wave_height_on_mesh_for_default_wave_model)
{
    const Sim sys = sim_with_mesh(
        test_data::read("tutorials/stable_rolling_cube_test.yml"),
        test_data::read("tutorials/cube.stl"));
    ssc::kinematics::PointMatrix w = sys.get_waves(a.random<double>());
    ASSERT_EQ(200, w.m.cols());
    for (long i = 0; i < 200; ++i) {
        ASSERT_DOUBLE_EQ(0, (double)w.m(2, i));
    }
}

TEST_F(SimTest, LONG_waves_test_on_test_ship)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/test_ship_in_waves.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 4.79, 0.479);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
    ASSERT_EQ(11, res.size());
    ASSERT_NEAR(0, body0(res[0]).x(), EPS);
    ASSERT_NEAR(0, body0(res[0]).y(), EPS);
    ASSERT_NEAR(-5, body0(res[0]).z(), EPS);
}

TEST_F(SimTest, LONG_froude_krylov)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/tutorial_05_froude_krylov.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 4.79, 0.479);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
}

TEST_F(SimTest, LONG_test_ship_damping)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/tutorial_04_damping.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 20, 1);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
    ASSERT_EQ(21, res.size());
    ASSERT_FALSE(std::isnan(body0(res.back()).z()));
    ASSERT_EQ(body0(res.back()).z(), body0(res.back()).z());  // Check if nan
}

TEST_F(SimTest, DISABLED_LONG_bug_2655)
{
    const auto yaml = SimulatorYamlParser(test_data::read("yaml/bug_2655.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 1.4, 0.1);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
    ASSERT_EQ(15, res.size());
    ASSERT_NEAR(-0.228388, body0(res.back()).w(), 1e-6);
}

TEST_F(SimTest, LONG_propulsion_and_resistance)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("yaml/propulsion_and_resistance.yml")).parse();
    ssc::data_source::DataSource commands;
    commands.set<double>("propeller(rpm)", 100 * (2 * PI) / 60.);
    commands.set<double>("propeller(P/D)", 1.064935);
    const size_t N = 250;
    ssc::solver::Scheduler scheduler(0, N, 1);
    // const auto res = simulate<ssc::solver::EulerStepper>(yaml, test_ship_stl, scheduler,
    // commands); // ABa 23/05/25 : Required to make test successful with new forced DoFs
    // implementation. Otherwise, numerical errors with EulerStepper lead to non physical
    // differences.
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler, commands);
    ASSERT_EQ(N + 1, res.size());
    ASSERT_EQ(13, res.at(0).x.size());
    const double tolerance = 1e-15;
    for (size_t i = 0; i <= N; ++i) {
        const double t = res.at(i).t;
        ASSERT_LE(2.79963 * (t - 40), body0(res.at(i)).x());
        ASSERT_NEAR(0, body0(res.at(i)).y(), tolerance);
        ASSERT_NEAR(1, body0(res.at(i)).z(), tolerance);
        ASSERT_LE(2.79963 * (1 - exp(-0.012 * t)), body0(res.at(i)).u()) << i;
        ASSERT_NEAR(0, body0(res.at(i)).v(), tolerance);
        ASSERT_NEAR(0, body0(res.at(i)).w(), tolerance);
        ASSERT_NEAR(-0.00109667 * t, body0(res.at(i)).p(), 8E-2);
        ASSERT_NEAR(0, body0(res.at(i)).q(), tolerance) << "i = " << i;
        ASSERT_NEAR(0, body0(res.at(i)).r(), tolerance) << "i = " << i;
    }
}

TEST_F(SimTest, DISABLED_LONG_bug_2641)
{
    const auto yaml = SimulatorYamlParser(test_data::read("yaml/bug_2641.yml")).parse();
    ssc::data_source::DataSource commands;
    commands.set<double>("propeller(rpm)", 5 * (2 * PI));
    commands.set<double>("propeller(P/D)", 0.67);
    ssc::solver::Scheduler scheduler(0, 5, 1);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler, commands);
    ASSERT_LT(body0(res.back()).v(), -0.003);
}

TEST_F(SimTest, bug_in_exact_hydrostatic)
{
    const auto yaml =
        SimulatorYamlParser(test_data::read("tutorials/tutorial_02_exact_hydrostatic.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 0.1, 0.4);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("yaml/bug_in_exact_hydrostatic.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler);
    for (auto r : res) {
        ASSERT_FALSE(std::isnan(r.x.front()));
    }
}

ssc::kinematics::EulerAngles
convert(const double qr, const double qi, const double qj, const double qk);
ssc::kinematics::EulerAngles
convert(const double qr, const double qi, const double qj, const double qk)
{
    using namespace ssc::kinematics;
    Eigen::Quaternion<double> quat(qr, qi, qj, qk);
    const RotationMatrix R = quat.toRotationMatrix();
    return ssc::kinematics::euler_angles<INTRINSIC, CHANGING_ANGLE_ORDER, 3, 2, 1>(R);
}

TEST_F(SimTest, rolling_cube_with_big_mesh)
{
    double eps = 1E-1;
    ssc::solver::Scheduler scheduler(0, 1, 0.1);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("yaml/new_oscillating_cube_example.yml"),
        test_data::read("tutorials/big_cube.stl"),
        scheduler);
    std::vector<double> phi;
    for (const auto& r : res) {
        ASSERT_NEAR(0, body0(r).x(), 1e-6);
        ASSERT_NEAR(0, body0(r).y(), 1e-6);
        ASSERT_NEAR(0, body0(r).z(), 1e-6);
        ASSERT_NEAR(0, body0(r).u(), 1e-6);
        ASSERT_NEAR(0, body0(r).v(), 1e-6);
        ASSERT_NEAR(0, body0(r).w(), 1e-6);
        ASSERT_NEAR(0, body0(r).q(), eps);
        ASSERT_NEAR(0, body0(r).r(), eps);
        const auto angle = convert(body0(r).qr(), body0(r).qi(), body0(r).qj(), body0(r).qk());
        ASSERT_NEAR(0, angle.theta, eps);
        ASSERT_NEAR(0, angle.psi, eps);
        phi.push_back(angle.phi);
    }
    ASSERT_EQ(11, phi.size());
    eps = 1E-3;  // (1e-3 * 180 / pi) = 0.05729 degree
    ASSERT_NEAR(0.43633, phi[0], eps);
    ASSERT_NEAR(0.43768, phi[1], eps);
    ASSERT_NEAR(0.44174, phi[2], 2 * eps);
    ASSERT_NEAR(0.44851, phi[3], 3 * eps);
    ASSERT_NEAR(0.45801, phi[4], 4 * eps);
    ASSERT_NEAR(0.47024, phi[5], 5 * eps);
    ASSERT_NEAR(0.48522, phi[6], 6 * eps);
    ASSERT_NEAR(0.50295, phi[7], 7 * eps);
    ASSERT_NEAR(0.52343, phi[8], 8 * eps);
    ASSERT_NEAR(0.54663, phi[9], 8 * eps);
    ASSERT_NEAR(0.57250, phi[10], 9 * eps);
}

TEST_F(SimTest, LONG_bug_2714_heading_keeping)
{
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("controller(psi_co)", 0);
    const auto yaml =
        SimulatorYamlParser(test_data::read("yaml/bug_2714_heading_keeping.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 0.1, 0.1);
    const auto res =
        simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler, command_listener);
    ASSERT_EQ(2, res.size());
}

TEST_F(SimTest, LONG_bug_2714_station_keeping)
{
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("controller(x_co)", 0);
    command_listener.set<double>("controller(y_co)", 0);
    command_listener.set<double>("controller(psi_co)", 0);
    const auto yaml =
        SimulatorYamlParser(test_data::read("yaml/bug_2714_station_keeping.yml")).parse();
    ssc::solver::Scheduler scheduler(0, 0.1, 0.1);
    const auto res =
        simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler, command_listener);
    ASSERT_EQ(2, res.size());
}

TEST_F(SimTest, DISABLED_LONG_bug_2732)
{
    const auto yaml = test_data::read("yaml/bug_2732.yml");
    ListOfObservers observer(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("Prop. & rudder(rpm)", 50);
    command_listener.set<double>("Prop. & rudder(P/D)", 1);
    command_listener.set<double>("Prop. & rudder(beta)", 0);
    auto sys = sim_with_mesh(yaml, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(0, 0.1, 0.4);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    ASSERT_NO_THROW(ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer));
}

TEST_F(SimTest, LONG_bug_2838)
{
    const auto yaml = test_data::read("yaml/bug_2838.yml");
    ListOfObservers observer(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("PropRudd(rpm)", 50);
    command_listener.set<double>("PropRudd(P/D)", 1);
    command_listener.set<double>("PropRudd(beta)", 0);
    auto sys = sim_with_mesh(yaml, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(0, 0.4, 0.1);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    const auto m = get_map(observer);
    ASSERT_EQ(2, m.size());
    const auto it = m.find("Mz(PropRudd,TestShip,TestShip)");
    ASSERT_NE(m.end(), it);
    ASSERT_EQ(5, it->second.size());
    ASSERT_GT(std::abs(it->second.back()), 0);
}

TEST_F(SimTest, LONG_bug_2845)
{
    const auto yaml = test_data::read("yaml/bug_2845.yml");
    ListOfObservers observer(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("PropRudd(rpm)", 50);
    command_listener.set<double>("PropRudd(P/D)", 1);
    command_listener.set<double>("PropRudd(beta)", 0.8);
    auto sys = sim_with_mesh(yaml, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(0, 0.1, 0.1);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    const auto m = get_map(observer);
    ASSERT_EQ(10, m.size());
    const auto it_x = m.find("Mx(PropRudd,TestShip,TestShip)");
    ASSERT_NE(m.end(), it_x);
    ASSERT_EQ(2, it_x->second.size());
    const auto it_y = m.find("My(PropRudd,TestShip,TestShip)");
    ASSERT_NE(m.end(), it_y);
    ASSERT_EQ(2, it_y->second.size());
    const auto it_z = m.find("Mz(PropRudd,TestShip,TestShip)");
    ASSERT_NE(m.end(), it_z);
    ASSERT_EQ(2, it_z->second.size());
    const auto that_Fx = m.find("Fx(PropRudd,TestShip,PropRudd)");
    ASSERT_NE(m.end(), that_Fx);
    ASSERT_EQ(2, that_Fx->second.size());
    const auto that_Fy = m.find("Fy(PropRudd,TestShip,PropRudd)");
    ASSERT_NE(m.end(), that_Fy);
    ASSERT_EQ(2, that_Fy->second.size());
    const auto that_Fz = m.find("Fz(PropRudd,TestShip,PropRudd)");
    ASSERT_NE(m.end(), that_Fz);
    ASSERT_EQ(2, that_Fz->second.size());
    const auto that_Mx = m.find("Mx(PropRudd,TestShip,PropRudd)");
    ASSERT_NE(m.end(), that_Mx);
    ASSERT_EQ(2, that_Mx->second.size());
    const auto that_My = m.find("My(PropRudd,TestShip,PropRudd)");
    ASSERT_NE(m.end(), that_My);
    ASSERT_EQ(2, that_My->second.size());
    const auto that_Mz = m.find("Mz(PropRudd,TestShip,PropRudd)");
    ASSERT_NE(m.end(), that_Mz);
    ASSERT_EQ(2, that_Mz->second.size());
    // Check that torques Mx, My, Mz expressed in TestShip frame are correctly evaluated
    // using the wrench transport equation, using transport vector (OGx, OGy=0, OGz)
    const double OGx = 0.258;  // Position of the center of gravity in the body frame, cf. input
                               // YAML bodies[0]/dynamics/centre of inertia/x
    const double OGz = 2.5;
    ASSERT_SMALL_RELATIVE_ERROR(
        that_Mx->second.back() - that_Fy->second.back() * OGz,
        it_x->second.back(),
        1E-8);
    ASSERT_SMALL_RELATIVE_ERROR(
        that_My->second.back() + that_Fx->second.back() * OGz - that_Fz->second.back() * OGx,
        it_y->second.back(),
        1E-8);
    ASSERT_SMALL_RELATIVE_ERROR(
        that_Mz->second.back() + that_Fy->second.back() * OGx,
        it_z->second.back(),
        1E-8);
    ASSERT_SMALL_RELATIVE_ERROR(that_Mz->second.back(), 0.0, 1E-8);
}

TEST_F(SimTest, LONG_can_retrieve_maneuvering_force)
{
    const auto yaml = test_data::read("yaml/bug_2845.yml");
    ListOfObservers observer(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("PropRudd(rpm)", 50);
    command_listener.set<double>("PropRudd(P/D)", 1);
    command_listener.set<double>("PropRudd(beta)", 0.8);
    auto sys = sim_with_mesh(yaml, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(0, 0.4, 0.1);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    const auto m = get_map(observer);
    ASSERT_EQ(10, m.size());
    const auto it = m.find("Fx(Fman,TestShip,TestShip)");
    ASSERT_NE(m.end(), it);
    ASSERT_EQ(5, it->second.size());
}

TEST_F(SimTest, LONG_can_use_commands_in_maneuvering_model)
{
    const auto yaml = test_data::read("yaml/maneuvering_with_commands.yml");
    ListOfObservers observer(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    command_listener.check_in(__PRETTY_FUNCTION__);
    command_listener.set<double>("PropRudd(rpm)", 50);
    command_listener.set<double>("PropRudd(P/D)", 1);
    command_listener.set<double>("PropRudd(beta)", 0.8);
    auto sys = sim_with_mesh(yaml, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(0, 0.4, 0.1);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    command_listener.check_out();
    const auto m = get_map(observer);
    ASSERT_EQ(4, m.size());
    const auto it = m.find("Fx(F1,TestShip,TestShip)");
    ASSERT_NE(m.end(), it);
    ASSERT_EQ(5, it->second.size());
    ASSERT_NEAR(50, it->second.at(1), 1E-8);
}

TEST_F(SimTest, linear_hydrostatics_without_waves)
{
    const double T = 10;
    const double dt = 0.1;
    ssc::solver::Scheduler scheduler(0, T, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("yaml/test_ship_linear_hydrostatics_without_waves.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler);

    const double k = 100002.8;
    const double m = 253310;
    const double z0 = 1;
    const double w0 = 1;
    const double omega = sqrt(k / m);
    const double zeq = -0.099;

    auto z = [z0, w0, omega, zeq](const double t) {
        return (z0 - zeq) * cos(omega * t) + w0 / omega * sin(omega * t) + zeq;
    };
    const double eps = 1E-5;
    for (size_t i = 0; i < res.size(); ++i) {
        const double t = res.at(i).t;
        const double model = z(t);
        const double simulation = body0(res.at(i)).z();
        ASSERT_NEAR(0, body0(res.at(i)).x(), eps) << "i = " << i;
        ASSERT_NEAR(0, body0(res.at(i)).y(), eps) << "i = " << i;
        ASSERT_NEAR(model, simulation, eps) << "i = " << i;
    }
}

TEST_F(SimTest, LONG_linear_hydrostatics_with_waves)
{
    const double T = 20;
    const double dt = 0.1;
    ssc::solver::Scheduler scheduler(0, T, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("yaml/test_ship_linear_hydrostatics_with_waves.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler);

    const double eps = 1E-3;
    EXPECT_NEAR(1, body0(res.at(0)).z(), eps);
    EXPECT_NEAR(1.0977655768203616, body0(res.at(1)).z(), eps);
    EXPECT_NEAR(1.1908080668425538, body0(res.at(2)).z(), eps);
    EXPECT_NEAR(1.2787602739058979, body0(res.at(3)).z(), eps);
    EXPECT_NEAR(1.3612750909238365, body0(res.at(4)).z(), eps);
    EXPECT_NEAR(1.4380268698370129, body0(res.at(5)).z(), eps);
    EXPECT_NEAR(1.5087127069308661, body0(res.at(6)).z(), eps);
    EXPECT_NEAR(1.5730536384569165, body0(res.at(7)).z(), eps);
    EXPECT_NEAR(1.6307957418487593, body0(res.at(8)).z(), eps);
    EXPECT_NEAR(1.6817111381931509, body0(res.at(9)).z(), eps);
    EXPECT_NEAR(1.725598892002085, body0(res.at(10)).z(), eps);
    EXPECT_NEAR(1.7622858047320056, body0(res.at(11)).z(), eps);
    EXPECT_NEAR(1.7916270989098795, body0(res.at(12)).z(), eps);
    EXPECT_NEAR(1.8135069901513805, body0(res.at(13)).z(), eps);
}

TEST_F(SimTest, LONG_can_simulate_radiation_damping)
{
    const double T = 12;
    const double dt = 0.2;
    std::ofstream of("test_ship.hdb");
    of << test_data::read("hdb/test_ship.hdb");
    ssc::data_source::DataSource command_listener;
    command_listener.check_in(__PRETTY_FUNCTION__);
    command_listener.set<double>("propeller(rpm)", 50);
    command_listener.set<double>("propeller(P/D)", 1);
    command_listener.set<double>("propeller(beta)", 0.8);
    command_listener.check_out();
    ssc::solver::Scheduler scheduler(0, T, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("yaml/test_ship_radiation_damping.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler,
        command_listener);
    ASSERT_NEAR(0.64349959363750842, body0(res.at(5)).x(), 1E-3);
}

TEST_F(SimTest, can_use_added_mass_matrix_from_precalr_file)
{
    const std::string filename = "ONRT_SIMMAN.raodb.ini";
    std::ofstream of(filename);
    of << test_data::read("tutorials/ONRT_SIMMAN.raodb.ini");
    of.close();
    const double T = 1;
    const double dt = 0.2;
    ssc::solver::Scheduler scheduler(0, T, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(
        test_data::read("tutorials/tutorial_12_precal_r.yml"),
        test_data::read("tutorials/cube.stl"),
        scheduler);
    ASSERT_NEAR(0.011316202309435556, body0(res.at(5)).x(), 1E-3);
    remove(filename.c_str());
}

TEST_F(SimTest, bug_2963_should_not_be_able_to_use_fast_hydrostatic_without_specifying_wave_model)
{
    ssc::solver::Scheduler scheduler(0, 1, 1);
    ASSERT_THROW(
        simulate<ssc::solver::RK4Stepper>(
            test_data::read("yaml/bug_2963_hs_fast.yml"),
            test_data::read("tutorials/cube.stl"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, bug_2963_should_not_be_able_to_use_exact_hydrostatic_without_specifying_wave_model)
{
    ssc::solver::Scheduler scheduler(0, 1, 1);
    ASSERT_THROW(
        simulate<ssc::solver::RK4Stepper>(
            test_data::read("yaml/bug_2963_hs_exact.yml"),
            test_data::read("tutorials/cube.stl"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, bug_2963_should_not_be_able_to_use_froude_krylov_without_specifying_wave_model)
{
    ssc::solver::Scheduler scheduler(0, 1, 1);
    ASSERT_THROW(
        simulate<ssc::solver::RK4Stepper>(
            test_data::read("yaml/bug_2963_fk.yml"),
            test_data::read("tutorials/cube.stl"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, bug_2963_should_not_be_able_to_use_GM_without_specifying_wave_model)
{
    ssc::solver::Scheduler scheduler(0, 1, 1);
    ASSERT_THROW(
        simulate<ssc::solver::RK4Stepper>(
            test_data::read("yaml/bug_2963_gm.yml"),
            test_data::read("tutorials/cube.stl"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, bug_2963_should_not_be_able_to_use_diffraction_without_specifying_wave_model)
{
    ssc::solver::Scheduler scheduler(0, 1, 1);
    ASSERT_THROW(
        simulate<ssc::solver::RK4Stepper>(
            test_data::read("yaml/bug_2963_diff.yml"),
            test_data::read("tutorials/cube.stl"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, bug_3003_crash_in_manoeuvring_model)
{
    const double T = 0.1;
    const double dt = 0.1;
    ssc::solver::Scheduler scheduler(0, T, dt);
    const auto res =
        simulate<ssc::solver::RK4Stepper>(test_data::read("yaml/bug_3003.yml"), scheduler);

    const double eps = 1E-10;
    ASSERT_GT(res.size(), 0);
    ASSERT_NEAR(-0.099, body0(res.at(0)).z(), eps);
}

TEST_F(SimTest, bug_2984)
{
    const auto yaml = test_data::read("yaml/bug_2984.yml");
    auto input = SimulatorYamlParser(yaml).parse();
    boost::replace_all(
        input.bodies[0].external_forces[0].yaml,
        "  x: {value: -53.319, unit: m}\n"
        "  y: {value: -3.750, unit: m}\n"
        "  z: {value: 6.799, unit: m}\n",
        "  x: {value: 0, unit: m}\n"
        "  y: {value: 0, unit: m}\n"
        "  z: {value: 0, unit: m}\n");

    ListOfObservers observer(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    command_listener.set<double>("propeller(rpm)", 120);
    command_listener.set<double>("propeller(P/D)", 1);
    command_listener.set<double>("propeller(beta)", 0);
    command_listener.set<double>("propeller(rpm)", 120);
    command_listener.set<double>("propeller(P/D)", 1);
    command_listener.set<double>("propeller(beta)", 0);

    auto sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(0, 0.1, 0.1);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    const auto m = get_map(observer);
    ASSERT_EQ(6, m.size());
    const auto Fx = m.find("Fx(propeller,ship,ship)");
    ASSERT_NE(m.end(), Fx);
    ASSERT_EQ(2, Fx->second.size());
    ASSERT_NEAR(69248324.336179808, Fx->second.back(), 1E-6);
    const auto Fy = m.find("Fy(propeller,ship,ship)");
    ASSERT_NE(m.end(), Fy);
    ASSERT_EQ(2, Fy->second.size());
    ASSERT_NEAR(0, Fy->second.back(), 1E-8);
    const auto Fz = m.find("Fz(propeller,ship,ship)");
    ASSERT_NE(m.end(), Fz);
    ASSERT_EQ(2, Fz->second.size());
    ASSERT_NEAR(-4842314.553259261, Fz->second.back(), 1E-6);

    ASSERT_NEAR(4 * PI / 180., std::atan2(-Fz->second.back(), Fx->second.back()), 1E-6);
}

TEST_F(SimTest, bug_3217_hdb_interpolation_in_direction_incorrect_LONG)
{
    const double t0 = 0;
    const double T = 0.1;
    const double dt = 0.1;
    std::ofstream hdb("v00_complet_FK_diffr.hdb");
    hdb << test_data::read("tutorials/test_ship.hdb");
    std::ofstream stl("test_ship.stl");
    stl << test_data::read("tutorials/cube.stl");
    const auto yaml = test_data::read("yaml/bug_3217.yml");
    ListOfObservers observers(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    auto input = SimulatorYamlParser(yaml).parse();

    const auto original_yaml = input.environment.at(0).yaml;

    // Results for 0.001 deg
    auto sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observers);
    auto m = get_map(observers);
    ASSERT_EQ(6, m.size());
    ASSERT_EQ(2, m["Fx(diffraction,TestShip,TestShip)"].size());
    const double Fx_001 = m["Fx(diffraction,TestShip,TestShip)"].back();
    const double Fy_001 = m["Fy(diffraction,TestShip,TestShip)"].back();
    const double Fz_001 = m["Fz(diffraction,TestShip,TestShip)"].back();
    const double Mx_001 = m["Mx(diffraction,TestShip,TestShip)"].back();
    const double My_001 = m["My(diffraction,TestShip,TestShip)"].back();
    const double Mz_001 = m["Mz(diffraction,TestShip,TestShip)"].back();

    // Results for 0 deg
    boost::replace_all(input.environment.at(0).yaml, "value: 0.001", "value: 0");
    sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler2(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler2, observers);
    m = get_map(observers);

    ASSERT_EQ(6, m.size());
    ASSERT_EQ(4, m["Fx(diffraction,TestShip,TestShip)"].size());
    const double Fx_0 = m["Fx(diffraction,TestShip,TestShip)"].back();
    const double Fy_0 = m["Fy(diffraction,TestShip,TestShip)"].back();
    const double Fz_0 = m["Fz(diffraction,TestShip,TestShip)"].back();
    const double Mx_0 = m["Mx(diffraction,TestShip,TestShip)"].back();
    const double My_0 = m["My(diffraction,TestShip,TestShip)"].back();
    const double Mz_0 = m["Mz(diffraction,TestShip,TestShip)"].back();

    // Results for 30 deg
    input.environment.at(0).yaml = original_yaml;
    boost::replace_all(input.environment.at(0).yaml, "value: 0.001", "value: 30");
    sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler3(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler3, observers);
    m = get_map(observers);
    ASSERT_EQ(6, m.size());
    ASSERT_EQ(6, m["Fx(diffraction,TestShip,TestShip)"].size());
    const double Fx_30 = m["Fx(diffraction,TestShip,TestShip)"].back();
    const double Fy_30 = m["Fy(diffraction,TestShip,TestShip)"].back();
    const double Fz_30 = m["Fz(diffraction,TestShip,TestShip)"].back();
    const double Mx_30 = m["Mx(diffraction,TestShip,TestShip)"].back();
    const double My_30 = m["My(diffraction,TestShip,TestShip)"].back();
    const double Mz_30 = m["Mz(diffraction,TestShip,TestShip)"].back();

    // Results at 0.001 deg should be closer to results at 0 deg than to results at 30 deg
    ASSERT_LT(std::abs(Fx_0 - Fx_001), std::abs(Fx_30 - Fx_001));
    ASSERT_LT(std::abs(Fy_0 - Fy_001), std::abs(Fy_30 - Fy_001));
    ASSERT_LT(std::abs(Fz_0 - Fz_001), std::abs(Fz_30 - Fz_001));

    ASSERT_LT(std::abs(Mx_0 - Mx_001), std::abs(Mx_30 - Mx_001));
    ASSERT_LT(std::abs(My_0 - My_001), std::abs(My_30 - My_001));
    ASSERT_LT(std::abs(Mz_0 - Mz_001), std::abs(Mz_30 - Mz_001));
}

TEST_F(SimTest, bug_3227_wave_angle_mirroing_problem_for_diffraction_LONG)
{
    const double t0 = 0;
    const double T = 0.1;
    const double dt = 0.1;
    std::ofstream hdb("v00_complet_FK_diffr.hdb");
    hdb << test_data::read("tutorials/test_ship.hdb");
    std::ofstream stl("test_ship.stl");
    stl << test_data::read("tutorials/cube.stl");
    const auto yaml = test_data::read("yaml/bug_3227.yml");

    ListOfObservers observers(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    auto input = SimulatorYamlParser(yaml).parse();

    // Results for 30 deg
    auto sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observers);
    auto m = get_map(observers);
    ASSERT_EQ(6, m.size());
    ASSERT_EQ(2, m["Fx(diffraction,TestShip,TestShip)"].size());
    const double Fx_for_waves_propagating_to_plus_30 =
        m["Fx(diffraction,TestShip,TestShip)"].back();
    const double Fy_for_waves_propagating_to_plus_30 =
        m["Fy(diffraction,TestShip,TestShip)"].back();
    const double Fz_for_waves_propagating_to_plus_30 =
        m["Fz(diffraction,TestShip,TestShip)"].back();
    const double Mx_for_waves_propagating_to_plus_30 =
        m["Mx(diffraction,TestShip,TestShip)"].back();
    const double My_for_waves_propagating_to_plus_30 =
        m["My(diffraction,TestShip,TestShip)"].back();
    const double Mz_for_waves_propagating_to_plus_30 =
        m["Mz(diffraction,TestShip,TestShip)"].back();

    // Results for -30 deg
    boost::replace_all(input.environment.at(0).yaml, "value: 30", "value: -30");
    sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler2(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler2, observers);
    m = get_map(observers);

    ASSERT_EQ(6, m.size());
    ASSERT_EQ(4, m["Fx(diffraction,TestShip,TestShip)"].size());
    const double Fx_for_waves_propagating_to_minus_30 =
        m["Fx(diffraction,TestShip,TestShip)"].back();
    const double Fy_for_waves_propagating_to_minus_30 =
        m["Fy(diffraction,TestShip,TestShip)"].back();
    const double Fz_for_waves_propagating_to_minus_30 =
        m["Fz(diffraction,TestShip,TestShip)"].back();
    const double Mx_for_waves_propagating_to_minus_30 =
        m["Mx(diffraction,TestShip,TestShip)"].back();
    const double My_for_waves_propagating_to_minus_30 =
        m["My(diffraction,TestShip,TestShip)"].back();
    const double Mz_for_waves_propagating_to_minus_30 =
        m["Mz(diffraction,TestShip,TestShip)"].back();

    // No sign change for Fx, Fz & My when switching from waves propagating to +30 to waves
    // propagating to -30
    ASSERT_GE(Fx_for_waves_propagating_to_plus_30 * Fx_for_waves_propagating_to_minus_30, 0);
    ASSERT_GE(Fz_for_waves_propagating_to_plus_30 * Fz_for_waves_propagating_to_minus_30, 0);
    ASSERT_GE(My_for_waves_propagating_to_plus_30 * My_for_waves_propagating_to_minus_30, 0);

    // Sign change for Fx, Fz & My when switching from waves propagating to +30 to waves propagating
    // to -30
    ASSERT_LE(Fy_for_waves_propagating_to_plus_30 * Fy_for_waves_propagating_to_minus_30, 0);
    ASSERT_LE(Mx_for_waves_propagating_to_plus_30 * Mx_for_waves_propagating_to_minus_30, 0);
    ASSERT_LE(Mz_for_waves_propagating_to_plus_30 * Mz_for_waves_propagating_to_minus_30, 0);
}

TEST_F(SimTest, bug_3230_advance_speed_not_taken_into_account_properly_for_diffraction_forces_LONG)
{
    const double t0 = 0;
    const double T = 0.1;
    const double dt = 0.1;
    // Scoped so both streams close before the simulation reads the files back
    {
        std::ofstream hdb("ship_2008.HDB");
        hdb << test_data::read("hdb/bug_3230.hdb");
        std::ofstream stl("ship_2008.stl");
        stl << test_data::read("tutorials/cube.stl");
    }
    const auto yaml = test_data::read("yaml/bug_3230.yml");

    ListOfObservers observers(parse_output(yaml));
    ssc::data_source::DataSource command_listener;
    auto input = SimulatorYamlParser(yaml).parse();

    auto sys = sim_with_mesh(input, test_ship_stl, 0, command_listener);
    ssc::solver::Scheduler scheduler(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observers);
    auto m = get_map(observers);
    ASSERT_EQ(6, m.size());
    ASSERT_EQ(2, m["Fx(diffraction,ship,ship)"].size());
    ASSERT_DOUBLE_EQ(53642.093327203918, m["Fx(diffraction,ship,ship)"].at(1));
}

TEST_F(SimTest, bug_3207_radiation_damping_crashes_LONG)
{
    std::ofstream hdb("bug_3207.hdb");
    hdb << test_data::read("hdb/test_ship.hdb");
    auto input = SimulatorYamlParser(test_data::read("yaml/bug_3207.yml")).parse();
    const double t0 = 0;
    const double T = 15;
    const double dt = 0.2;
    ssc::solver::Scheduler scheduler(t0, T, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(input, test_ship_stl, scheduler);
    ASSERT_EQ(76, res.size());
}

TEST_F(SimTest, bug_3241_blocked_dof_interpolation_problem_LONG)
{
    const double t0 = 0;
    const double T = 15;
    const double dt = 0.1;
    const auto yaml = test_data::read("yaml/bug_3241.yml");
    ListOfObservers observers(parse_output(yaml));
    auto input = SimulatorYamlParser(yaml).parse();

    auto sys = sim_with_mesh(input, test_ship_stl);
    ssc::solver::Scheduler scheduler(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observers);
    auto m = get_map(observers);
    ASSERT_EQ(1, m.size());
    ASSERT_EQ(151, m["u(dtmb)"].size());
    ASSERT_NE(m["u(dtmb)"].at(0), m["u(dtmb)"].at(150));
    ASSERT_DOUBLE_EQ(1.531, m["u(dtmb)"].at(0));
    ASSERT_DOUBLE_EQ(1, m["u(dtmb)"].at(50));
    ASSERT_DOUBLE_EQ(1.5, m["u(dtmb)"].at(100));
    ASSERT_DOUBLE_EQ(0, m["u(dtmb)"].at(150));
}

TEST_F(SimTest, issue_20_constant_force)
{
    const double t0 = 0;
    const double T = 15;
    const double dt = 0.1;
    const auto yaml = test_data::read("yaml/issue_20.yml");
    ListOfObservers observers(parse_output(yaml));
    auto input = SimulatorYamlParser(yaml).parse();

    auto sys = sim_with_mesh(input, test_ship_stl);
    ssc::solver::Scheduler scheduler(t0, T, dt);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observers);
}

TEST_F(SimTest, bug_3187)
{
    ssc::solver::Scheduler scheduler(0, 11, 1);
    // const std::vector<Res> res =
    // simulate<ssc::solver::EulerStepper>(test_data::read("yaml/bug_3187.yml"), scheduler); // ABa
    // 23/05/25 : Required to make test successful with new forced DoFs implementation. Otherwise,
    // numerical errors with EulerStepper lead to non physical differences.
    const std::vector<Res> res =
        simulate<ssc::solver::RK4Stepper>(test_data::read("yaml/bug_3187.yml"), scheduler);

    ASSERT_DOUBLE_EQ(1, res.at(0).x[3]);
    ASSERT_DOUBLE_EQ(1, res.at(1).x[3]);
    ASSERT_DOUBLE_EQ(666, res.at(2).x[3]);
    ASSERT_DOUBLE_EQ(667, res.at(3).x[3]);
    ASSERT_DOUBLE_EQ(668, res.at(4).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(5).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(6).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(7).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(8).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(9).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(10).x[3]);
    ASSERT_DOUBLE_EQ(669, res.at(11).x[3]);
}

TEST_F(SimTest, bug_3185_should_detect_frame_toto_does_not_exist)
{
    ssc::solver::Scheduler scheduler(0, 11, 1);
    ASSERT_THROW(
        simulate<ssc::solver::EulerStepper>(
            test_data::read("yaml/bug_3185_with_invalid_frame.yml"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, bug_3185_should_simulate_properly)
{
    ssc::solver::Scheduler scheduler(0, 11, 1);
    simulate<ssc::solver::EulerStepper>(test_data::read("yaml/bug_3185.yml"), scheduler);
}

TEST_F(SimTest, bug_3185_all_data_should_be_there)
{
    const std::string yaml = test_data::read("yaml/bug_3185.yml");
    ListOfObservers observer(parse_output(yaml));
    const auto input = SimulatorYamlParser(yaml).parse();
    auto sys = get_system(input, 0);
    ssc::solver::Scheduler scheduler(0, 0.1, 0.1);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    const auto m = get_map(observer);
    ASSERT_EQ(13, m.size());
    ASSERT_NE(m.end(), m.find("t"));
    ASSERT_NE(m.end(), m.find("Fx(portside propeller,dtmb,dtmb)"));
    ASSERT_NE(m.end(), m.find("Fy(portside propeller,dtmb,dtmb)"));
    ASSERT_NE(m.end(), m.find("Fz(portside propeller,dtmb,dtmb)"));
    ASSERT_NE(m.end(), m.find("Mx(portside propeller,dtmb,dtmb)"));
    ASSERT_NE(m.end(), m.find("My(portside propeller,dtmb,dtmb)"));
    ASSERT_NE(m.end(), m.find("Mz(portside propeller,dtmb,dtmb)"));
    ASSERT_NE(m.end(), m.find("Fx(portside propeller,dtmb,NED)"));
    ASSERT_NE(m.end(), m.find("Fy(portside propeller,dtmb,NED)"));
    ASSERT_NE(m.end(), m.find("Fz(portside propeller,dtmb,NED)"));
    ASSERT_NE(m.end(), m.find("Mx(portside propeller,dtmb,NED)"));
    ASSERT_NE(m.end(), m.find("My(portside propeller,dtmb,NED)"));
    ASSERT_NE(m.end(), m.find("Mz(portside propeller,dtmb,NED)"));
}

TEST_F(SimTest, bug_3185_check_values)
{
    const std::string yaml = test_data::read("yaml/bug_3185.yml");
    ListOfObservers observer(parse_output(yaml));
    const auto input = SimulatorYamlParser(yaml).parse();
    auto sys = get_system(input, 0);
    ssc::solver::Scheduler scheduler(0, 0.1, 0.2);
    ssc::solver::quicksolve<ssc::solver::EulerStepper>(sys, scheduler, observer);
    auto m = get_map(observer);

    const auto Fx_prop = m["Fx(portside propeller,dtmb,portside propeller)"];
    const auto Fy_prop = m["Fy(portside propeller,dtmb,portside propeller)"];
    const auto Fz_prop = m["Fz(portside propeller,dtmb,portside propeller)"];
    const auto Mx_prop = m["Mx(portside propeller,dtmb,portside propeller)"];
    const auto My_prop = m["My(portside propeller,dtmb,portside propeller)"];
    const auto Mz_prop = m["Mz(portside propeller,dtmb,portside propeller)"];
    const auto Fx_ned = m["Fx(portside propeller,dtmb,NED)"];
    const auto Fy_ned = m["Fy(portside propeller,dtmb,NED)"];
    const auto Fz_ned = m["Fz(portside propeller,dtmb,NED)"];
    const auto Mx_ned = m["Mx(portside propeller,dtmb,NED)"];
    const auto My_ned = m["My(portside propeller,dtmb,NED)"];
    const auto Mz_ned = m["Mz(portside propeller,dtmb,NED)"];

    const double phi = PI / 3;
    const double theta = PI / 4;
    const double psi = PI / 6;
    // Rz(psi)*Ry(theta)*Rx(phi), cf. https://math.stackexchange.com/a/3081640
    double R[3][3];
    using std::cos;
    using std::sin;
    R[0][0] = cos(theta) * cos(psi);
    R[0][1] = cos(psi) * sin(theta) * sin(phi) - cos(phi) * sin(psi);
    R[0][2] = cos(phi) * sin(psi) * sin(theta) + sin(phi) * sin(psi);
    R[1][0] = cos(theta) * sin(psi);
    R[1][1] = cos(phi) * cos(psi) + sin(theta) * sin(phi) * sin(psi);
    R[1][2] = cos(phi) * sin(psi) * sin(theta) - sin(phi) * cos(psi);
    R[2][0] = -sin(psi);
    R[2][1] = cos(theta) * sin(phi);
    R[2][2] = cos(theta) * cos(phi);

    const size_t n = Fx_prop.size();
    for (size_t i = 1; i < n; ++i) {
        const double fx_prop = Fx_prop.at(i);
        const double fy_prop = Fy_prop.at(i);
        const double fz_prop = Fz_prop.at(i);
        const double mx_prop = Mx_prop.at(i);
        const double my_prop = My_prop.at(i);
        const double mz_prop = Mz_prop.at(i);
        const double fx_ned = Fx_ned.at(i);
        const double fy_ned = Fy_ned.at(i);
        const double fz_ned = Fz_ned.at(i);
        const double mx_ned = Mx_ned.at(i);
        const double my_ned = My_ned.at(i);
        const double mz_ned = Mz_ned.at(i);
        // Norm should be preserved
        ASSERT_DOUBLE_EQ(
            fx_prop * fx_prop + fy_prop * fy_prop + fz_prop * fz_prop,
            fx_ned * fx_ned + fy_ned * fy_ned + fz_ned * fz_ned);
        ASSERT_DOUBLE_EQ(
            mx_prop * mx_prop + my_prop * my_prop + mz_prop * mz_prop,
            mx_ned * mx_ned + my_ned * my_ned + mz_ned * mz_ned);

        // Thrust should be rotated properly
        ASSERT_DOUBLE_EQ(R[0][0] * fx_prop + R[0][1] * fy_prop + R[0][2] * fz_prop, fx_ned);
        ASSERT_DOUBLE_EQ(R[1][0] * fx_prop + R[1][1] * fy_prop + R[1][2] * fz_prop, fy_ned);
        ASSERT_DOUBLE_EQ(R[2][0] * fx_prop + R[2][1] * fy_prop + R[2][2] * fz_prop, fz_ned);

        // Torque should be rotated properly
        ASSERT_DOUBLE_EQ(R[0][0] * mx_prop + R[0][1] * my_prop + R[0][2] * mz_prop, mx_ned);
        ASSERT_DOUBLE_EQ(R[1][0] * mx_prop + R[1][1] * my_prop + R[1][2] * mz_prop, my_ned);
        ASSERT_DOUBLE_EQ(R[2][0] * mx_prop + R[2][1] * my_prop + R[2][2] * mz_prop, mz_ned);
    }
}

TEST_F(SimTest, LONG_can_use_controllers_to_output_commands)
{
    const auto yaml =
        SimulatorYamlParser(
            test_data::read("yaml/propulsion_and_resistance.yml") +
            test_data::read(
                "yaml/dummy_controllers_and_commands_for_propulsion_and_resistance.yml"))
            .parse();
    const size_t N = 250;
    ssc::solver::Scheduler scheduler(0, N, 1);
    // const std::vector<Res> res = simulate<ssc::solver::EulerStepper>(yaml, test_ship_stl,
    // scheduler); // ABa 23/05/25 : Required to make test successful with new forced DoFs
    // implementation. Otherwise, numerical errors with EulerStepper lead to non physical
    // differences.
    const std::vector<Res> res = simulate<ssc::solver::RK4Stepper>(yaml, test_ship_stl, scheduler);
    ASSERT_EQ(N + 1, res.size());
    ASSERT_EQ(13, res.at(0).x.size());
    const double tolerance = 1e-15;
    for (size_t i = 0; i <= N; ++i) {
        const double t = res.at(i).t;
        ASSERT_LE(2.79963 * (t - 40), body0(res.at(i)).x());
        ASSERT_NEAR(0, body0(res.at(i)).y(), tolerance);
        ASSERT_NEAR(1, body0(res.at(i)).z(), tolerance);
        ASSERT_LE(2.79963 * (1 - exp(-0.012 * t)), body0(res.at(i)).u()) << i;
        ASSERT_NEAR(0, body0(res.at(i)).v(), tolerance);
        ASSERT_NEAR(0, body0(res.at(i)).w(), tolerance);
        ASSERT_NEAR(-0.00109667 * t, body0(res.at(i)).p(), 8E-2);
        ASSERT_NEAR(0, body0(res.at(i)).q(), tolerance) << "i = " << i;
        ASSERT_NEAR(0, body0(res.at(i)).r(), tolerance) << "i = " << i;
    }
}

TEST_F(SimTest, LONG_can_simulate_heading_keeping_using_controllers)
{
    const auto yaml = SimulatorYamlParser(
                          test_data::read("yaml/heading_keeping_base.yml") +
                          test_data::read("yaml/heading_keeping_controllers.yml"))
                          .parse();
    const size_t N = 800;
    ssc::solver::Scheduler scheduler(0, N, 1);
    const std::vector<Res> res = simulate<ssc::solver::EulerStepper>(yaml, scheduler);
    ASSERT_EQ(N + 1, res.size());
    ASSERT_EQ(13, res.at(0).x.size());
    const double tolerance = 1e-15;
    for (size_t i = 400; i <= N; ++i) {
        // forced states
        ASSERT_NEAR(0, body0(res.at(i)).w(), tolerance);
        ASSERT_NEAR(0, body0(res.at(i)).p(), tolerance);
        ASSERT_NEAR(0, body0(res.at(i)).q(), tolerance);
        // heading
        const auto angle = convert(
            body0(res.at(i)).qr(),
            body0(res.at(i)).qi(),
            body0(res.at(i)).qj(),
            body0(res.at(i)).qk());
        ASSERT_NEAR(60 * PI / 180, angle.psi, 6e-3);
    }
}

TEST_F(SimTest, LONG_can_simulate_heading_with_non_constant_controllers_setpoints)
{
    std::stringstream heading_keeping_controllers;
    heading_keeping_controllers << "setpoints:\n"
                                << "    - t: [0, 100, 200, 300]\n"
                                << "      psi_co: {unit: deg, values: [30, 40, 50, 60]}\n"
                                << "controllers:\n"
                                << "    - type: PID\n"
                                << "      dt: 1\n"
                                << "      state weights:\n"
                                << "        psi: 1\n"
                                << "      setpoint: psi_co\n"
                                << "      command: PSPropRudd(beta)\n"
                                << "      name: PID1\n"
                                << "      gains:\n"
                                << "        Kp: -1\n"
                                << "        Ki: 0\n"
                                << "        Kd: -1\n"
                                << "    - type: PID\n"
                                << "      dt: 1\n"
                                << "      state weights:\n"
                                << "        psi: 1\n"
                                << "      setpoint: psi_co\n"
                                << "      command: SBPropRudd(beta)\n"
                                << "      name: PID2\n"
                                << "      gains:\n"
                                << "        Kp: -1\n"
                                << "        Ki: 0\n"
                                << "        Kd: -1\n"
                                << "    \n";

    const auto yaml =
        SimulatorYamlParser(
            test_data::read("yaml/heading_keeping_base.yml") + heading_keeping_controllers.str())
            .parse();
    const size_t N = 800;
    ssc::solver::Scheduler scheduler(0, N, 1);
    const std::vector<Res> res = simulate<ssc::solver::EulerStepper>(yaml, scheduler);
    ASSERT_EQ(N + 1, res.size());
    ASSERT_EQ(13, res.at(0).x.size());
    const double tolerance = 1e-15;
    for (size_t i = 400; i <= N; ++i) {
        // forced states
        ASSERT_NEAR(0, body0(res.at(i)).w(), tolerance);
        ASSERT_NEAR(0, body0(res.at(i)).p(), tolerance);
        ASSERT_NEAR(0, body0(res.at(i)).q(), tolerance);
        // heading
        const auto angle = convert(
            body0(res.at(i)).qr(),
            body0(res.at(i)).qi(),
            body0(res.at(i)).qj(),
            body0(res.at(i)).qk());
        ASSERT_NEAR(60 * PI / 180, angle.psi, 6e-3);
    }
}

TEST_F(SimTest, should_throw_if_a_controller_has_an_unknown_type)
{
    ssc::solver::Scheduler scheduler(0, 11, 1);
    ASSERT_THROW(
        simulate<ssc::solver::EulerStepper>(
            test_data::read("tutorials/tutorial_01_falling_ball.yml") +
                test_data::read("yaml/setpoints.yml") + test_data::read("yaml/controllers.yml") +
                test_data::read("yaml/unknown_controller.yml"),
            scheduler),
        InvalidInputException);
}

TEST_F(SimTest, a_damped_body_drifts_at_the_speed_of_a_uniform_current)
{
    std::string yaml = test_data::read("tutorials/tutorial_01_falling_ball.yml");
    boost::replace_all(
        yaml,
        "environment models: []",
        "environment models:\n"
        "  - model: no waves\n"
        "    constant sea elevation in NED frame: {value: 0, unit: m}\n"
        "  - model: constant UW current\n"
        "    velocity: {value: 1, unit: m/s}\n"
        "    orientation: {value: 0, unit: deg}");
    boost::replace_all(yaml, "u: {value: 1, unit: m/s}", "u: {value: 0, unit: m/s}");
    // Mass 1E6 kg against 1E6 N.s/m: the velocity relative to the water decays in 1 s
    boost::replace_all(
        yaml,
        "      - model: gravity",
        "      - model: linear damping\n"
        "        damping matrix at the center of gravity projected in the body frame:\n"
        "            row 1: [1E6,0,0,0,0,0]\n"
        "            row 2: [0,1E6,0,0,0,0]\n"
        "            row 3: [0,0,1E6,0,0,0]\n"
        "            row 4: [0,0,0,1E6,0,0]\n"
        "            row 5: [0,0,0,0,1E6,0]\n"
        "            row 6: [0,0,0,0,0,1E6]");
    const double dt = 0.1;
    const size_t steps_in_last_second = 10;
    ssc::solver::Scheduler scheduler(0, 30, dt);
    const auto res = simulate<ssc::solver::RK4Stepper>(yaml, scheduler);
    const auto& one_second_earlier = res.at(res.size() - 1 - steps_in_last_second);
    const double ground_speed =
        (body0(res.back()).x() - body0(one_second_earlier).x()) / (steps_in_last_second * dt);
    ASSERT_NEAR(1, ground_speed, 1E-6);
}

TEST_F(SimTest, waves_should_use_the_finite_depth_dispersion_relation)
{
    const double h = 5;
    // Shallow enough for the depth to change k, deep enough to avoid the shallow-water warning
    const double omega = 1;
    std::string yaml = test_data::read("yaml/simple_waves.yml");
    boost::replace_all(
        yaml,
        "depth: {value: 0, unit: m}",
        "depth: {value: " + std::to_string(h) + ", unit: m}");
    boost::replace_all(
        yaml,
        "omega0: {value: 0.05, unit: rad/s}",
        "omega0: {value: " + std::to_string(omega) + ", unit: rad/s}");
    const EnvironmentAndFrames env = get_system(yaml, 0).get_env();
    const auto waves = dynamic_cast<const SurfaceElevationFromWaves*>(env.w.get());
    ASSERT_TRUE(waves != nullptr);
    const std::vector<double> k = waves->get_models().at(0)->get_spectrum().k;
    ASSERT_EQ(1, k.size());
    ASSERT_DOUBLE_EQ(omega * omega, env.g * k.at(0) * std::tanh(k.at(0) * h));
}

namespace {
// Fails before Sim::dx_dt can write past the end of an undersized derivative vector.
struct DerivativeSizeCheckingSim : public Sim {
    explicit DerivativeSizeCheckingSim(const Sim& sim) : Sim(sim) {}
    void dx_dt(const StateType& x, StateType& dxdt, const double t) override
    {
        ASSERT_EQ(x.size(), dxdt.size());
        Sim::dx_dt(x, dxdt, t);
    }
};
}  // namespace

TEST_F(SimTest, should_initialize_outputs_of_several_bodies)
{
    const std::string yaml = test_data::read("tutorials/tutorial_01_falling_ball.yml");
    auto input = SimulatorYamlParser(yaml).parse();
    input.bodies.push_back(
        SimulatorYamlParser(boost::replace_all_copy(yaml, "ball", "ball2")).parse().bodies.front());
    DerivativeSizeCheckingSim sim(get_system(input, 0));
    ASSERT_EQ(26, sim.state.size());
    sim.initialize_system_outputs_before_first_observation();
}
