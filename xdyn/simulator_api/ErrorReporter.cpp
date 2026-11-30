#include "xdyn/simulator_api/ErrorReporter.hpp"

#include <functional>
#include <sstream>

#include <yaml-cpp/exceptions.h>

#include "ssc/exception_handling.hpp"
#include "ssc/json/JSONException.hpp"
#include "ssc/solver.hpp"
#include "ssc/text_file_reader.hpp"
#include "ssc/websocket.hpp"

#include "xdyn/exceptions/ConnexionError.hpp"
#include "xdyn/exceptions/GRPCError.hpp"
#include "xdyn/exceptions/InternalErrorException.hpp"
#include "xdyn/exceptions/InvalidInputException.hpp"
#include "xdyn/exceptions/MeshException.hpp"
#include "xdyn/exceptions/NumericalErrorException.hpp"

namespace {
constexpr const char* invalid_input_prefix =
    "The input you provided is invalid & we cannot simulate. ";
constexpr const char* network_prefix = "Network error: ";
constexpr const char* internal_prefix =
    "This error should never arise & is clearly a sign of a bug in xdyn: ";
constexpr const char* internal_hint =
    "Please send the support team the input YAML file(s), the STL file if there is one, the command line and this message.";
constexpr const char* diverged_prefix = "The simulation has diverged and cannot continue: ";
constexpr const char* solver_hint =
    "Maybe you can use another solver? For example, if you used a Euler integration scheme, maybe the simulation can be run with a Runge-Kutta 4 solver (--solver rk4) or a Runge-Kutta-Cash-Karp solver (--solver rkck).";
}  // namespace

void ErrorReporter::run_and_report_errors(const std::function<void(void)>& f)
{
    reset();
    try {
        f();
    } catch (const InvalidInputException& e) {
        set(Status::INVALID_INPUT, invalid_input_prefix + e.get_message(), e.hint(), e.location());
    } catch (const TextFileReaderException& e) {
        set(Status::INVALID_INPUT, invalid_input_prefix + e.get_message(), e.hint(), e.location());
    } catch (const InternalErrorException& e) {
        set(Status::INTERNAL_ERROR, internal_prefix + e.get_message(), internal_hint, e.location());
    } catch (const MeshException& e) {
        set(Status::INVALID_INPUT,
            std::string(invalid_input_prefix) +
                "A problem was detected with the STL file (mesh): " + e.get_message(),
            e.hint(),
            e.location());
    } catch (const GRPCError& e) {
        set(Status::INVALID_INPUT,
            std::string(invalid_input_prefix) +
                "A problem was detected when using a remote model (gRPC): " + e.get_message(),
            e.hint(),
            e.location());
    } catch (const NumericalErrorException& e) {
        set(Status::SIMULATION_ERROR, diverged_prefix + e.get_message(), solver_hint, e.location());
    } catch (const ssc::websocket::WebSocketException& e) {
        set(Status::NETWORK_ERROR,
            std::string(network_prefix) +
                "Unable to launch the websocket server: maybe the port you specified is not available? The full error message was: " +
                e.get_message(),
            "Run 'sudo lsof -i :<port>' to see which process uses the port, or choose another one with the -p flag.",
            e.location());
    } catch (const ConnexionError& e) {
        set(Status::NETWORK_ERROR,
            std::string(network_prefix) +
                "This simulation requires xdyn to connect to a server but there was a problem with that connection: " +
                e.get_message(),
            e.hint(),
            e.location());
    } catch (const ssc::json::Exception& e) {
        set(Status::INVALID_INPUT,
            std::string(invalid_input_prefix) +
                "There is a syntax problem with the supplied JSON: " + e.get_message(),
            e.hint(),
            e.location());
    } catch (const ssc::exception_handling::Exception& e) {
        set(Status::INTERNAL_ERROR,
            std::string(internal_prefix) + "The following problem was detected: " + e.get_message(),
            internal_hint,
            e.location());
    } catch (const YAML::Exception& e) {
        std::stringstream s;
        s << invalid_input_prefix << "There is a syntax problem with the YAML";
        if (not(e.mark.is_null())) {
            s << " line " << e.mark.line + 1 << ", column " << e.mark.column + 1;
        }
        s << ": " << e.msg << ".";
        set(Status::INVALID_INPUT, s.str());
    } catch (const std::exception& e) {
        set(Status::INTERNAL_ERROR, internal_prefix + std::string(e.what()), internal_hint);
    }
    if (contains_errors())
        xdyn::report(diagnostic);
}

bool ErrorReporter::contains_errors() const
{
    return diagnostic.status != Status::OK;
}

std::string ErrorReporter::get_message() const
{
    return contains_errors() ? xdyn::to_text(diagnostic) : "";
}

ErrorReporter::Status ErrorReporter::get_status() const
{
    return diagnostic.status;
}

const xdyn::Diagnostic& ErrorReporter::get_diagnostic() const
{
    return diagnostic;
}

void ErrorReporter::reset()
{
    diagnostic = xdyn::Diagnostic();
}

void ErrorReporter::set(
    const Status status,
    const std::string& message,
    const std::string& hint,
    const std::string& location)
{
    diagnostic.status = status;
    diagnostic.message = message;
    diagnostic.hint = hint;
    diagnostic.location = location;
}

bool succeeds(
    ErrorReporter& reporter,
    const bool catch_exceptions,
    const std::function<void(void)>& f)
{
    xdyn::with_diagnostic_sink(xdyn::write_to_stderr, [&reporter, catch_exceptions, &f] {
        if (catch_exceptions) {
            reporter.run_and_report_errors(f);
        } else {
            f();
        }
    });
    return not(reporter.contains_errors());
}
