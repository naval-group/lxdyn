#pragma once

#include <map>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ssc/random_data_generator/DataGenerator.hpp"

class ListOfObservers;

class EverythingObserverTest : public ::testing::Test {
protected:
    EverythingObserverTest();
    ssc::random_data_generator::DataGenerator a;
};
