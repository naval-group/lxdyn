#pragma once

#include <string>

namespace ssc {
namespace data_source {
class DataSource;

/**
 *  \brief Generic API for a module usable by the DataSource.
 *  \details The primary responsibility of any module is to compute its outputs
 *  from its inputs (which are given by DataSource). As it does not maintain its
 *  states, all of its methods are const. If you add states to a class deriving
 *  from DataSourceModule, there is no guarantee that the simulation will be
 *  repeatable.
 *  \ingroup data_source
 *  \section ex1 Example
 *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest example
 *  \section ex2 Expected output
 *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest expected
 * output
 */
class DataSourceModule {
public:
    DataSourceModule(DataSource* const data_source, const std::string& module_name);
    virtual ~DataSourceModule() = default;

    /**
     *  \brief Clones the current module
     *  \details This method is called by the DataSource when adding a
     *  module so we can have a container with pointers to each module.
     *  \returns Typically, std::shared_ptr<DataSourceModule>(new DataSourceModule(*this));
     *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest
     * enclosing_method_example
     */
    virtual DataSourceModule* clone() const = 0;
    /**
     *  \brief Clones the module & updates the referenced DataSource
     *  \returns
     *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest
     * enclosing_method_example
     */
    virtual DataSourceModule* clone(DataSource* const data_source) const = 0;

    /**
     *  \brief Sets all output signals of the module.
     *  \details This method is used by the DataSource:
     *  - When adding a module (so the DataSource can build the forward/
     *  reverse-dependency chain), in which case the DataSource sets itself
     *  to "read only" mode.
     *  - When querying a value computed by that module
     *  \returns Nothing
     *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest
     * enclosing_method_example
     */
    virtual void update() const = 0;

    /**
     *  \brief Returns the *module* name (not the *system* name)
     *  \details This method is only virtual so that it may be tracked by
     *  mocks but the default implementation should suffice in most cases.
     *  \returns Name of the module.
     *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest
     * enclosing_method_example
     */
    virtual std::string get_name() const;

    /**
     *  \brief Populates the emitting DataSource with the module's states
     *  \details This method is systematically called when adding a module
     *  to a DataSource. By default it doesn't do anything (and therefore
     *  only needs to be overriden for "statefull" modules).
     *  \returns Nothing
     *  \snippet data_source/unit_tests/src/DataSourceModuleTest.cpp DataSourceModuleTest
     * enclosing_method_example
     */
    virtual void initialize() const;

    DataSourceModule(const DataSourceModule& rhs, DataSource* const data_source)
        : ds(data_source), module_name_(rhs.module_name_)
    {
    }

protected:
    DataSource* ds;

private:
    std::string module_name_;
};

// This macro is meant to simplify the creation of modules: only the update() method needs to be
// defined to have a functional module
#define DECLARE_MODULE(name__)                                                                  \
    class name__ /* NOLINT(bugprone-macro-parentheses): a class name */                         \
        : public ssc::data_source::DataSourceModule {                                           \
    public:                                                                                     \
        name__(ssc::data_source::DataSource* const data_source, const std::string& module_name) \
            : ssc::data_source::DataSourceModule(data_source, module_name)                      \
        {                                                                                       \
        }                                                                                       \
                                                                                                \
        name__(const name__& rhs, ssc::data_source::DataSource* const data_source)              \
            : ssc::data_source::DataSourceModule(rhs, data_source)                              \
        {                                                                                       \
        }                                                                                       \
                                                                                                \
        ssc::data_source::DataSourceModule* clone() const                                       \
        {                                                                                       \
            return new name__(*this);                                                           \
        }                                                                                       \
                                                                                                \
        ssc::data_source::DataSourceModule* clone(                                              \
            ssc::data_source::DataSource* const data_source) const                              \
        {                                                                                       \
            return new name__(*this, data_source);                                              \
        }                                                                                       \
                                                                                                \
        void update() const;                                                                    \
    };

#define MODULE(name__, code)                                                                    \
    class name__ /* NOLINT(bugprone-macro-parentheses): a class name */                         \
        : public ssc::data_source::DataSourceModule {                                           \
    public:                                                                                     \
        name__(ssc::data_source::DataSource* const data_source, const std::string& module_name) \
            : ssc::data_source::DataSourceModule(data_source, module_name)                      \
        {                                                                                       \
        }                                                                                       \
                                                                                                \
        name__(const name__& rhs, ssc::data_source::DataSource* const data_source)              \
            : ssc::data_source::DataSourceModule(rhs, data_source)                              \
        {                                                                                       \
        }                                                                                       \
                                                                                                \
        ssc::data_source::DataSourceModule* clone() const                                       \
        {                                                                                       \
            return new name__(*this);                                                           \
        }                                                                                       \
        ssc::data_source::DataSourceModule* clone(                                              \
            ssc::data_source::DataSource* const data_source) const                              \
        {                                                                                       \
            return new name__(*this, data_source);                                              \
        }                                                                                       \
        void update() const                                                                     \
        {                                                                                       \
            code;                                                                               \
        }                                                                                       \
    };
}  // namespace data_source
}  // namespace ssc
