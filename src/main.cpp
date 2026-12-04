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
// ---------- Features ----------

void hideMessage() {
    string inName, outName, msg, key;

    cout << "Image name (example cover.bmp): ";
    getline(cin, inName);
    vector<char> img = readFile(inName);
    int pos;
    if (!checkBMP(img, pos)) return;

    cout << "Type your secret message: ";
    getline(cin, msg);

    cout << "Password (press Enter for none): ";
    getline(cin, key);
    msg = xorText(msg, key);

    int freeBytes = img.size() - pos;
    if (HEADER_BITS + msg.size() * 8 > (size_t)freeBytes) {
        cout << "Message is too long! This image holds at most "
             << (freeBytes - HEADER_BITS) / 8 << " characters.\n";
        return;
    }

    cout << "Name for new image (example secret.bmp): ";
    getline(cin, outName);

    auto start = chrono::steady_clock::now();   // start timer (typing time is not counted)

    writeBits(img, pos, 'S', 8);            // marker so we can detect a hidden message later
    writeBits(img, pos, 'T', 8);
    writeBits(img, pos, msg.size(), 32);    // message length
    for (int k = 0; k < (int)msg.size(); k++)
        writeBits(img, pos, (unsigned char)msg[k], 8);

    ofstream out(outName, ios::binary);
    out.write(&img[0], img.size());
    if (!out) {
        cout << "Could not save the file!\n";
        return;
    }
    cout << "Done! " << msg.size() << " characters hidden in " << outName << endl;
    showTime(start);
}

void readMessage() {
    string name, key;

    cout << "Image name to read from: ";
    getline(cin, name);
    vector<char> img = readFile(name);
    int pos;
    if (!checkBMP(img, pos)) return;

    auto start = chrono::steady_clock::now();
    int freeBytes = img.size() - pos;
    if (readBits(img, pos, 8) != 'S' || readBits(img, pos, 8) != 'T') {
        cout << "No hidden message found in this image.\n";
        return;
    }

    unsigned int len = readBits(img, pos, 32);
    if (len * 8 > (unsigned int)(freeBytes - HEADER_BITS)) {
        cout << "Hidden data looks damaged.\n";
        return;
    }

    string msg = "";
    for (unsigned int k = 0; k < len; k++)
        msg += (char)readBits(img, pos, 8);
    auto end = chrono::steady_clock::now();     // stop before asking for the password

    cout << "Password (press Enter for none): ";
    getline(cin, key);
    msg = xorText(msg, key);

    cout << "Secret message: " << msg << endl;
    cout << "Time taken to extract: "
         << chrono::duration<double, milli>(end - start).count() << " ms\n";

    string answer;
    cout << "Save message to a text file? (y/n): ";
    getline(cin, answer);
    if (answer == "y") {
        ofstream out("message.txt");
        out << msg;
        cout << "Saved to message.txt\n";
    }
}
// Tells how many characters an image can hide
void showCapacity() {
    string name;
    cout << "Image name: ";
    getline(cin, name);
    vector<char> img = readFile(name);
    int pos;
    if (!checkBMP(img, pos)) return;

    int freeBytes = img.size() - pos;
    cout << "This image can hide up to " << (freeBytes - HEADER_BITS) / 8 << " characters.\n";
}
// Compares original and secret image to show how little changed
void compareImages() {
    string a, b;
    cout << "Original image: ";
    getline(cin, a);
    cout << "Image with hidden message: ";
    getline(cin, b);

    vector<char> img1 = readFile(a), img2 = readFile(b);
    int p1, p2;
    if (!checkBMP(img1, p1) || !checkBMP(img2, p2)) return;
    if (img1.size() != img2.size()) {
        cout << "Images have different sizes, cannot compare.\n";
        return;
    }

auto start = chrono::steady_clock::now();
    int changed = 0, biggest = 0;
    for (int i = p1; i < (int)img1.size(); i++) {
        int diff = (unsigned char)img1[i] - (unsigned char)img2[i];
        if (diff < 0) diff = -diff;
        if (diff > 0) changed++;
        if (diff > biggest) biggest = diff;
    }

    int total = img1.size() - p1;
    cout << "Changed bytes: " << changed << " out of " << total
         << " (" << 100.0 * changed / total << "%)\n";
    cout << "Biggest change in any byte: " << biggest
         << " (out of 255, so the eye cannot see it)\n";
    showTime(start);
}
int main() {
    string choice;
    while (choice != "5") {
        cout << "\n=== Image Steganography ===\n";
        cout << "1. Hide message\n2. Read message\n3. Check image capacity\n";
        cout << "4. Compare two images\n5. Exit\n";
        cout << "Choice: ";
        getline(cin, choice);

        if (choice == "1") hideMessage();
        else if (choice == "2") readMessage();
        else if (choice == "3") showCapacity();
        else if (choice == "4") compareImages();
    }
    return 0;
}



 