#include <iostream>
#include <string>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/err.h>

using namespace std;

// Utility function to print OpenSSL errors and terminate execution
void handleErrors() {
    ERR_print_errors_fp(stderr);
    abort();
}

int main() {
    int ret;
    string privKeyFileName, encFileName;

    // ==============================
    // 1. Read private key filename from user input
    // ==============================
    cout << "Enter the private key file name (e.g., private_key.pem): ";
    getline(cin, privKeyFileName);

    // ==============================
    // 2. Load the private key
    // ==============================
    // If the key is password-protected, OpenSSL will automatically prompt for it
    FILE* privKeyFile = fopen(privKeyFileName.c_str(), "rb");
    if (!privKeyFile) {
        cerr << "Error opening private key file." << endl;
        return 1;
    }

    EVP_PKEY* privKey = PEM_read_PrivateKey(privKeyFile, NULL, NULL, NULL);
    fclose(privKeyFile);

    if (!privKey) {
        cerr << "Error loading private key." << endl;
        handleErrors();
    }

    // ==============================
    // 3. Read encrypted file name
    // ==============================
    cout << "Enter the encrypted file name (e.g., file.txt.enc): ";
    getline(cin, encFileName);

    FILE* encFile = fopen(encFileName.c_str(), "rb");
    if (!encFile) {
        cerr << "Error opening encrypted (.enc) file." << endl;
        EVP_PKEY_free(privKey);
        return 1;
    }

    // ==============================
    // 4. Determine file size
    // ==============================
    fseek(encFile, 0, SEEK_END);
    long enc_file_size = ftell(encFile);
    fseek(encFile, 0, SEEK_SET);

    // ==============================
    // 5. Read metadata (lengths)
    // ==============================
    int encrypted_key_len, iv_len;
    fread(&encrypted_key_len, sizeof(int), 1, encFile);
    fread(&iv_len, sizeof(int), 1, encFile);

    // Compute ciphertext size:
    // total size - header (2 ints) - encrypted key - IV
    int ciphertext_len = enc_file_size - (sizeof(int) * 2) - encrypted_key_len - iv_len;

    // Allocate buffers
    unsigned char* encrypted_key = new unsigned char[encrypted_key_len];
    unsigned char* iv = new unsigned char[iv_len];
    unsigned char* ciphertext = new unsigned char[ciphertext_len];
    unsigned char* plaintext = new unsigned char[ciphertext_len]; // plaintext <= ciphertext

    // ==============================
    // 6. Read actual data from file
    // ==============================
    fread(encrypted_key, 1, encrypted_key_len, encFile);
    fread(iv, 1, iv_len, encFile);
    fread(ciphertext, 1, ciphertext_len, encFile);
    fclose(encFile);

    // ==============================
    // 7. Create envelope decryption context
    // ==============================
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) handleErrors();

    // ==============================
    // 8. Initialize envelope decryption
    // ==============================
    // Decrypts the encrypted AES key using the RSA private key
    ret = EVP_OpenInit(ctx, EVP_aes_128_cbc(), encrypted_key, encrypted_key_len, iv, privKey);
    if (ret != 1) handleErrors();

    // ==============================
    // 9. Decrypt ciphertext
    // ==============================
    int out_len1 = 0, out_len2 = 0;

    ret = EVP_OpenUpdate(ctx, plaintext, &out_len1, ciphertext, ciphertext_len);
    if (ret != 1) handleErrors();

    ret = EVP_OpenFinal(ctx, plaintext + out_len1, &out_len2);
    if (ret != 1) {
        cerr << "Decryption error: likely incorrect key password or corrupted file." << endl;
        handleErrors();
    }

    int plaintext_len = out_len1 + out_len2;

    // ==============================
    // 10. Clean up cryptographic context
    // ==============================
    EVP_PKEY_free(privKey);
    EVP_CIPHER_CTX_free(ctx);

    // ==============================
    // 11. Write decrypted output to file
    // ==============================
    string decFileName = encFileName + ".dec";
    FILE* decFile = fopen(decFileName.c_str(), "wb");

    if (decFile) {
        fwrite(plaintext, 1, plaintext_len, decFile);
        fclose(decFile);
        cout << "File successfully decrypted to: " << decFileName << endl;
    } else {
        cerr << "Error creating output file." << endl;
    }

    // ==============================
    // 12. Secure memory cleanup
    // ==============================
    // Clear sensitive data from memory before deallocation
    memset(plaintext, 0, ciphertext_len);

    delete[] encrypted_key;
    delete[] iv;
    delete[] ciphertext;
    delete[] plaintext;

    return 0;
}