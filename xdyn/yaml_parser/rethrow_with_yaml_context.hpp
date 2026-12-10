/*
 * rethrow_with_yaml_context.hpp
 */

#pragma once

#include <string>

struct YamlModel;

/** Call from a catch (...): rethrows an input error with the model's name and YAML line */
[[noreturn]] void rethrow_with_yaml_context(const YamlModel& yaml);

/** Call from a catch (const YAML::Exception&): rethrows an input error showing yaml with the
 * faulty line marked */
[[noreturn]] void rethrow_with_yaml_excerpt(const std::string& yaml);
