#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <H5Cpp.h>

namespace H5_Tools {
std::vector<std::string> split(const std::string& str, const std::string& delim = "/");

std::string ensureStringStartsAndEndsWithAPattern(const std::string& str, const std::string& delim);

std::string ensureStringStartsWithAPattern(const std::string& str, const std::string& delim);

std::string join(const std::vector<std::string>& v, const std::string& delim);

H5::DataSpace createDataSpace1DEmptyUnlimited();

H5::DataSpace createDataSpace1DUnlimited();

/**
 * creates a dataset, if not existing. Else, this function throws an
 *        exception
 * datasetName: Location of the dataset. May contain /,
 *                        indicating groups
 * Returns: the dataset descriptor
 */
H5::DataSet createDataSet(
    const H5::H5File& file,
    const std::string& datasetName,
    const H5::DataType& datasetType,
    const H5::DataSpace& space);

/**
 * checks if a dataset already exists in a HDF5 file
 * datasetName: Location of the dataset. May contain /,
 *                        indicating groups
 * Returns: boolean indicating whether the dataset existing
 */
bool doesDataSetExist(const H5::H5File& file, const std::string& datasetName);

H5::Group createMissingGroups(const H5::H5File& file, const std::string& datasetName);

H5::Group createMissingGroups(const H5::H5File& file, const std::vector<std::string>& datasetName);

/**
 * writes a string in a HDF5 file.
 * Note: This function creates the HDF5 if not existing
 * datasetName: Data set where to write the string content.
 *            Can use / to create group
 */
void write(
    const std::string& filename,
    const std::string& datasetName,
    const std::string& stringToWrite);

void write(
    const H5::H5File& file,
    const std::string& datasetName,
    const std::string& stringToWrite);

void write(
    const H5::H5File& file,
    char const* const datasetName,
    char const* const stringToWrite,
    const size_t sizeStringToWrite);

void write(const std::string& filename, const std::string& datasetName, const double& v);

void write(const H5::H5File& group, const std::string& datasetName, const double& v);

void write(
    const std::string& filename,
    const std::string& datasetName,
    const std::vector<double>& v);

void write(const H5::H5File& file, const std::string& datasetName, const std::vector<double>& v);

void write(
    const std::string& filename,
    const std::string& datasetName,
    const std::vector<std::vector<double>>& v);

void write(
    const H5::H5File& file,
    const std::string& datasetName,
    const std::vector<std::vector<double>>& v);

void write(
    const std::string& filename,
    const std::string& datasetName,
    const std::vector<std::vector<std::vector<double>>>& v);

void write(
    const H5::H5File& file,
    const std::string& datasetName,
    const std::vector<std::vector<std::vector<double>>>& v);

void read(const std::string& filename, const std::string& datasetName, double& res);

void read(const H5::H5File& file, const std::string& datasetName, double& res);

void read(const std::string& filename, const std::string& datasetName, std::vector<double>& res);

void read(const H5::H5File& file, const std::string& datasetName, std::vector<double>& res);

void read(
    const std::string& filename,
    const std::string& datasetName,
    std::vector<std::vector<double>>& res);

void read(
    const H5::H5File& file,
    const std::string& datasetName,
    std::vector<std::vector<double>>& res);

void read(
    const std::string& filename,
    const std::string& datasetName,
    std::vector<std::vector<std::vector<double>>>& res);

void read(
    const H5::H5File& file,
    const std::string& datasetName,
    std::vector<std::vector<std::vector<double>>>& res);

/**
 * creates an empty HDF5 file. It deletes the file if existing.
 */
void createEmptyHdf5File(const std::string& filename);

/**
 * checks if a HDF5 file exists and if not, it creates an
 *        empty HDF5 file.
 */
void ifFileDoesNotExistsCreateOne(const std::string& filename);

/**
 * creates and opens an empty. It deletes the file if existing.
 * Returns: Hdf5 file descriptor
 */
H5::H5File openEmptyHdf5File(const std::string& filename);

/**
 * opens an existing HDF5 file or creates ones.
 * Returns: Hdf5 file descriptor
 */
H5::H5File openOrCreateAHdf5File(const std::string& filename);
}  // namespace H5_Tools
