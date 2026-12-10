#pragma once

#include <gtest/gtest.h>

#include "ssc/random_data_generator.hpp"

#include "xdyn/controllers/CSVLineByLineReader.hpp"
#include "xdyn/controllers/TempFile.hpp"

class CSVLineByLineReaderTest : public ::testing::Test {
protected:
    CSVLineByLineReaderTest();
    CSVLineByLineReader get_reader() const;
    TempFile csv;
    ssc::random_data_generator::DataGenerator a;
};
