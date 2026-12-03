#include "xdyn/servers/serve_waves.hpp"

#include <string>

#include "ssc/text_file_reader.hpp"

#include "xdyn/core/EnvironmentAndFrames.hpp"
#include "xdyn/servers/AiryGRPC.hpp"
#include "xdyn/simulator_api/simulator_api.hpp"

namespace {
constexpr const char* default_yaml = R"(rotations convention: [psi, theta', phi'']

environmental constants:
    g: {value: 9.81, unit: m/s^2}
    rho: {value: 1026, unit: kg/m^3}
    nu: {value: 1.18e-6, unit: m^2/s}
environment models:
  - model: waves
    discretization:
       n: 128
       omega min: {value: 0.1, unit: rad/s}
       omega max: {value: 6, unit: rad/s}
       energy fraction: 0.999
    spectra:
      - model: airy
        depth: {value: 100, unit: m}
        seed of the random data generator: 0
        stretching:
          delta: 1
          h: {unit: m, value: 0}
        directional spreading:
           type: dirac
           waves propagating to: {value: 90, unit: deg}
        spectral density:
           type: dirac
           omega0: {value: 0.05, unit: rad/s}
           Hs: {value: 15, unit: m}
    output:
        frame of reference: NED
        mesh:
            xmin: {value: -10, unit: m}
            xmax: {value: 10, unit: m}
            nx: 21
            ymin: {value: -20, unit: m}
            ymax: {value: +20, unit: m}
            ny: 41
output:
   - format: hdf5
     filename: simple_waves.h5
     data: ['waves']
)";
}  // namespace

void serve_waves(const WavesServerOptions& options)
{
    validate(options);
    const std::string yaml =
        options.yaml_filenames.empty()
            ? default_yaml
            : ssc::text_file_reader::TextFileReader(options.yaml_filenames).get_contents();
    run_xdyn_airy_server(get_environment_for_wave_queries(yaml), options.port);
}
