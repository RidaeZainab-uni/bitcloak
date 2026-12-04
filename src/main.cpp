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
    }// bytes 10-13 of the header store the offset of the pixel data
    dataStart = (unsigned char)img[10] | ((unsigned char)img[11] << 8) |
                ((unsigned char)img[12] << 16) | ((unsigned char)img[13] << 24);
    if (dataStart < 54 || dataStart >= (int)img.size()) {
        cout << "Corrupted BMP header!\n";
        return false;
    }
    return true;
}

  // Writes the lowest 'count' bits of 'value' into the last bits of the image bytes
void writeBits(vector<char>& img, int& pos, unsigned int value, int count) {
    for (int i = count - 1; i >= 0; i--) {
        int bit = (value >> i) & 1;
        img[pos] = (img[pos] & 254) | bit;
        pos++;
    }
}

// Reads 'count' bits from the last bits of the image bytes
unsigned int readBits(const vector<char>& img, int& pos, int count) {
    unsigned int value = 0;
    for (int i = 0; i < count; i++) {
        value = value * 2 + (img[pos] & 1);
        pos++;
    }
    return value;
}
// Prints how many milliseconds passed since 'start'
void showTime(chrono::steady_clock::time_point start) {
    auto end = chrono::steady_clock::now();
    double ms = chrono::duration<double, milli>(end - start).count();
    cout << "Time taken: " << ms << " ms\n";
}

// Simple XOR "encryption": same function encrypts and decrypts
string xorText(string text, const string& key) {
    if (key.empty()) return text;
    for (int i = 0; i < (int)text.size(); i++)
        text[i] = text[i] ^ key[i % key.size()];
    return text;
}

// Message layout inside the image: 16 bits marker "ST", 32 bits length, then the message
const int HEADER_BITS = 16 + 32;

 