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
    string pubKeyFileName, clearFileName;

    // ==============================
    // 1. Read input file paths from user
    // ==============================
    cout << "Enter the public key file name (e.g., public_key.pem): ";
    getline(cin, pubKeyFileName);

    // ==============================
    // 2. Load recipient's public key
    // ==============================
    FILE* pubKeyFile = fopen(pubKeyFileName.c_str(), "rb");
    if (!pubKeyFile) {
        cerr << "Error opening public key file." << endl;
        return 1;
    }

    EVP_PKEY* pubKey = PEM_read_PUBKEY(pubKeyFile, NULL, NULL, NULL);
    fclose(pubKeyFile);

    if (!pubKey) {
        cerr << "Error loading public key." << endl;
        handleErrors();
    }

    // ==============================
    // 3. Read plaintext file name
    // ==============================
    cout << "Enter the file to encrypt: ";
    getline(cin, clearFileName);

    // ==============================
    // 4. Open plaintext file
    // ==============================
    FILE* clearFile = fopen(clearFileName.c_str(), "rb");
    if (!clearFile) {
        cerr << "Error opening input file." << endl;
        EVP_PKEY_free(pubKey);
        return 1;
    }

    // ==============================
    // 5. Get file size
    // ==============================
    fseek(clearFile, 0, SEEK_END);
    long clear_size = ftell(clearFile);
    fseek(clearFile, 0, SEEK_SET);

    // Check for excessively large files
    if (clear_size > INT_MAX) {
        cerr << "File too large for this example." << endl;
        fclose(clearFile);
        EVP_PKEY_free(pubKey);
        return 1;
    }

    // ==============================
    // 6. Read plaintext into memory
    // ==============================
    unsigned char* plaintext = new unsigned char[clear_size];

    if (fread(plaintext, 1, clear_size, clearFile) != (size_t)clear_size) {
        cerr << "Error reading input file." << endl;
        delete[] plaintext;
        fclose(clearFile);
        EVP_PKEY_free(pubKey);
        return 1;
    }

    fclose(clearFile);

    // ==============================
    // 7. Prepare EVP_Seal variables
    // ==============================
    int cipher_block_size = EVP_CIPHER_block_size(EVP_aes_128_cbc());
    int encrypted_key_len;
    int iv_len = EVP_CIPHER_iv_length(EVP_aes_128_cbc());
    int out_len1 = 0, out_len2 = 0;
    int ciphertext_len = 0;

    // ==============================
    // 8. Allocate buffers
    // ==============================
    // Buffer for encrypted symmetric key (RSA-encrypted AES key)
    unsigned char* encrypted_key = new unsigned char[EVP_PKEY_size(pubKey)];

    // Initialization Vector (IV)
    unsigned char* iv = new unsigned char[iv_len];

    // Ciphertext buffer (may be larger due to padding)
    unsigned char* ciphertext = new unsigned char[clear_size + cipher_block_size];

    // ==============================
    // 9. Create envelope encryption context
    // ==============================
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) handleErrors();

    // ==============================
    // 10. Initialize envelope encryption
    // ==============================
    // OpenSSL generates:
    // - a random AES key
    // - encrypts it with the RSA public key
    // - generates the IV
    ret = EVP_SealInit(ctx, EVP_aes_128_cbc(),
                       &encrypted_key, &encrypted_key_len,
                       iv, &pubKey, 1);
    if (ret != 1) handleErrors();

    // ==============================
    // 11. Encrypt plaintext
    // ==============================
    ret = EVP_SealUpdate(ctx, ciphertext, &out_len1, plaintext, clear_size);
    if (ret != 1) handleErrors();

    ret = EVP_SealFinal(ctx, ciphertext + out_len1, &out_len2);
    if (ret != 1) handleErrors();

    ciphertext_len = out_len1 + out_len2;

    // ==============================
    // 12. Secure cleanup of sensitive data
    // ==============================
    EVP_CIPHER_CTX_free(ctx);

    // Clear plaintext from memory
    memset(plaintext, 0, clear_size);
    delete[] plaintext;

    EVP_PKEY_free(pubKey);

    // ==============================
    // 13. Save encrypted output to file
    // ==============================
    string encFileName = clearFileName + ".enc";
    FILE* encFile = fopen(encFileName.c_str(), "wb");

    if (!encFile) {
        cerr << "Error creating encrypted output file." << endl;
        return 1;
    }

    // Write metadata (lengths)
    fwrite(&encrypted_key_len, sizeof(int), 1, encFile);
    fwrite(&iv_len, sizeof(int), 1, encFile);

    // Write actual encrypted data
    fwrite(encrypted_key, 1, encrypted_key_len, encFile);
    fwrite(iv, 1, iv_len, encFile);
    fwrite(ciphertext, 1, ciphertext_len, encFile);

    fclose(encFile);

    cout << "Encrypted file saved as: " << encFileName << endl;

    // ==============================
    // 14. Free remaining buffers
    // ==============================
    delete[] encrypted_key;
    delete[] iv;
    delete[] ciphertext;

    return 0;
}