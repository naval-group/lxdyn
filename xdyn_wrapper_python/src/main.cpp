#include "xdyn_version.h"
#include "xdyn_wrapper_python/src/py_pybind_additions.hpp"
#include "xdyn_wrapper_python/src/py_ssc.hpp"
#include "xdyn_wrapper_python/src/py_xdyn_core.hpp"
#include "xdyn_wrapper_python/src/py_xdyn_env.hpp"
#include "xdyn_wrapper_python/src/py_xdyn_exe.hpp"
#include "xdyn_wrapper_python/src/py_xdyn_force.hpp"
#include "xdyn_wrapper_python/src/py_xdyn_hdb.hpp"

namespace py = pybind11;

PYBIND11_MODULE(xdyn, m)
{
    m.doc() = "Python bindings for xdyn, a naval hydrodynamics simulator";
    py_add_module_xdyn_exe(m);
    py_add_module_ssc(m);
    py_add_module_xdyn_core(m);
    py_add_module_xdyn_env(m);
    py_add_module_xdyn_hdb(m);
    py_add_module_xdyn_force(m);

    m.attr("__version__") = XDYN_VERSION;
    m.attr("__commit__") = XDYN_COMMIT;
}
