#pragma once

#include <string>
#include <vector>

namespace ssc {
namespace text_file_reader {
/**
 *  This class was created to separate file reading from YAML parsing.
 *  It has the following responsibilities:
 *  - Attempt to read all the supplied text files & report any errors
 *  - Can return the contents read as a string
 */

class TextFileReader {
public:
    explicit TextFileReader(const std::string& filename);
    explicit TextFileReader(const std::vector<std::string>& filenames);
    std::string get_contents() const;

private:
    TextFileReader();
    void fill(const std::string& filename);
    std::string contents;
};
}  // namespace text_file_reader
}  // namespace ssc
