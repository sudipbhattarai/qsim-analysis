#ifndef UTILS_HH
#define UTILS_HH

#include <string>
#include <iostream>

using namespace std;

// Function to extract x and y shift information from a ROOT filename
inline string extractXY(const string& inRootFileName) {
    size_t startPos = inRootFileName.find("qsim_out_") + strlen("qsim_out_");
    size_t endPos = inRootFileName.rfind(".root");
    if (startPos == string::npos || endPos == string::npos || startPos >= endPos) {
        cerr << "Error: Invalid filename format: " << inRootFileName << endl;
        return "";
    }
    return inRootFileName.substr(startPos, endPos - startPos);
}

#endif // UTILS_HH

