#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
using namespace std;

// ---------- Helpers ----------

// Reads a file and returns all its bytes
vector<char> readFile(string name) {
    ifstream f(name, ios::binary);
    vector<char> data((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    return data;
}

// Checks that the file is a 24-bit BMP and gives back where the pixel data starts
bool checkBMP(const vector<char>& img, int& dataStart) {
    if (img.size() < 54) {
        cout << "Image not found or too small!\n";
        return false;
    }
    if (img[0] != 'B' || img[1] != 'M') {
        cout << "This is not a BMP file!\n";
        return false;
    }
    int bits = (unsigned char)img[28] | ((unsigned char)img[29] << 8);
    if (bits != 24) {
        cout << "Only 24-bit BMP images are supported (this one is " << bits << "-bit).\n";
        return false;
    }