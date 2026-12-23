//
// Created by CanhDo on 2025/05/10.
//

#include "utility/FileWriter.hpp"

FileWriter::FileWriter(const std::string fileName) {
    this->fileName = fileName;
    outFile.exceptions(std::ios::failbit | std::ios::badbit);
    outFile.open(fileName);
}

void FileWriter::close() {
    outFile.close();
}

void FileWriter::writeLine(const std::string &line) {
    outFile << line << '\n';
}

void FileWriter::writeLine(char *line) {
    outFile << line << '\n';
}

void FileWriter::writeEmptyLine() {
    outFile << '\n';
}

void FileWriter::write(const std::string &text) {
    outFile << text;
}

void FileWriter::write(char *text) {
    outFile << text;
}

std::string FileWriter::getFileName() const {
    return fileName;
}
