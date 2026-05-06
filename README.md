# Secure Hybrid Encryption: Digital Envelope Implementation with OpenSSL

> **University Project | Foundations Of Cybersecurity Laboratory**  
> **| University of Pisa**  
> A methodological implementation of the **Digital Envelope** technique using OpenSSL high-level APIs to ensure data confidentiality through hybrid cryptography.

| Info | Details |
| :--- | :--- |
| **👤 Author** | **Giovanni Del Bianco** |
| **💻 Language** | **C++** |
| **🛠️ Tools** | **OpenSSL (EVP API)**, **GCC**, **Makefile** |
| **🧠 Key Concepts** | **Hybrid Cryptography**, **RSA (Asymmetric)**, **AES-128-CBC (Symmetric)**, **Memory Safety**, **PKCS#7 Padding** |
| **🎯 Objective** | Implement a robust encryption and decryption system that overcomes the limitations of pure asymmetric cryptography by securely handling ephemeral symmetric keys and protecting sensitive memory. |


## 🚨 The Scenario: The Hybrid Cryptography Challenge

### 1. The Limitations of Pure Asymmetric Encryption
In the design of secure systems, relying solely on asymmetric cryptography (RSA) presents significant challenges in real-world production scenarios:

- **Performance:** RSA is computationally expensive and thousands of times slower than symmetric algorithms.  
- **Data Size Constraints:** The size of plaintext that can be encrypted with RSA is limited by the modulus size $n$. With a 2048-bit key and OAEP padding, the limit is only about 190 bytes. Encrypting large files is practically impossible without fragmentation.

---

### 2. The Key Exchange Dilemma
On the other hand, symmetric cryptography (AES) is extremely fast and capable of handling gigabytes of data, but it suffers from the key distribution problem: how can the secret key be securely delivered to the recipient without being intercepted by an attacker?

---

### 3. The Solution: The Digital Envelope
The goal of this laboratory is to implement the **Digital Envelope** technique, which leverages the strengths of both approaches through a hybrid method:

1. **Efficiency:** A random symmetric key (session key) is generated to encrypt the bulk data.  
2. **Secure Key Exchange:** The symmetric key, being small, is encrypted using the recipient’s RSA public key.  
3. **The Package:** The final result is a package containing the encrypted data (bulk data) and the protected session key (sealed key), allowing only the legitimate owner of the private key to decrypt the content.


## 🏗️ Architecture: The Digital Envelope Workflow

The project implements a **Hybrid Cryptographic System**. This architecture addresses the "Key Distribution Problem" by combining the speed of symmetric ciphers with the secure key-exchange capabilities of asymmetric encryption.

### The Logic of Hybrid Encryption
To ensure both security and performance, the process is divided into two main logical components:

1.  **Bulk Data Encryption (Symmetric):** The actual file is encrypted using **AES-128-CBC**. A random, ephemeral session key is generated automatically by OpenSSL for each operation.
2.  **Key Encapsulation (Asymmetric):** The ephemeral session key is "wrapped" (encrypted) using the recipient's **RSA-2048 Public Key**. 

### Process Flowchart
The following diagram illustrates how the `Seal` (Sender) and `Open` (Recipient) programs interact through the generated cryptographic container:

```mermaid
graph TD
    subgraph Sender_Side_Seal
        A[Plaintext File] -->|AES-128-CBC| B(Ciphertext)
        C[Random Session Key] -->|Used by| A
        D[Recipient Public Key] -->|RSA-2048| E(Encrypted Session Key)
        C --> D
    end

    B --> F{Digital Envelope .enc}
    E --> F
    G[Initialization Vector - IV] --> F

    F --> Recipient_Side_Open

    subgraph Recipient_Side_Open
        H{Digital Envelope .enc} --> I(Encrypted Session Key)
        H --> J(Ciphertext)
        K[Recipient Private Key] -->|RSA Decrypt| I
        I -->|Recovered Session Key| L(Symmetric Decryption)
        J --> L
        L --> M[Original Plaintext File]
    end
```


## 🛠️ Phase 1: Cryptographic Infrastructure (CLI)

Before executing the C++ applications, a robust **Public Key Infrastructure (PKI)** must be established. This phase utilizes the OpenSSL Command Line Interface (CLI) to generate 2048-bit RSA keys, ensuring a high security margin for modern cryptographic needs.

### 1. Secure Private Key Generation
We generate an RSA private key protected by a passphrase. To prevent unauthorized access if the file is stolen, the key is encrypted at rest using the **AES-128** algorithm.

```bash
openssl genrsa -aes128 -out private_key.pem 2048
```

*   **Security Insight**: Storing a private key in "plain text" on a disk is a critical vulnerability. By utilizing the `-aes128` flag, the key remains encrypted on the filesystem, and the `Open` application will automatically prompt the user for the passphrase to unlock it during execution.

### 2. Public Key Extraction
The sender (`Seal` program) only requires the public component to wrap the ephemeral session key. We derive the public key from the encrypted private key as follows:

```bash
openssl rsa -in private_key.pem -pubout -out public_key.pem
```

*   **Logic Note**: The resulting `public_key.pem` is intended for distribution to any party wishing to send secure data, while the `private_key.pem` must remain under the exclusive control of the recipient.


## 🚀 Phase 2: The "Seal" Pipeline (Sender Logic)

The `seal` application acts as the sender in the Digital Envelope process. Its primary responsibility is to create a secure package that can be transmitted over an insecure channel. This is achieved by leveraging the **EVP (High-Level Cryptographic Functions)** API provided by OpenSSL.

### 1. Envelope Initialization (`EVP_SealInit`)
The core of the "Sealing" process is handled by a single high-level function: `EVP_SealInit`. When this function is called with the recipient's **RSA Public Key**, it automatically performs three critical security operations:
*   **Key Generation**: It generates a secure, random **AES-128-CBC** symmetric key.
*   **Key Wrapping**: It encrypts (wraps) that symmetric key using the provided RSA public key.
*   **IV Generation**: It generates a random Initialization Vector (IV) required for the CBC mode of AES.

### 2. Data Encryption and Padding
Once the envelope is initialized, the file content is processed:
*   **`EVP_SealUpdate`**: Processes the plaintext buffer, performing symmetric encryption in a single pass.
*   **`EVP_SealFinal`**: Handles the **PKCS#7 padding**. Since block ciphers require data to be a multiple of the block size, this function adds the necessary bytes to the final block to ensure cryptographic integrity.

### 3. Output File Structure (`.enc`)
To ensure the recipient (`Open` program) can parse the data, we implemented a custom binary file format. The data is written to the `.enc` file in the following strict sequence:

| Field | Type | Description |
| :--- | :--- | :--- |
| **EK Length** | `int` (32-bit) | The size of the encrypted symmetric key. |
| **IV Length** | `int` (32-bit) | The size of the Initialization Vector. |
| **Encrypted Key** | `bytes` | The session key wrapped with RSA. |
| **IV** | `bytes` | The random vector used for AES. |
| **Ciphertext** | `bytes` | The actual encrypted content of the file. |


## 📂 Phase 3: The "Open" Pipeline (Recipient Logic)

The `open` application represents the recipient's side of the communication. It is responsible for parsing the cryptographic container, unwrapping the session key, and restoring the original data.

### 1. Secure Private Key Loading
The process starts by loading the recipient's **RSA Private Key**.
*   **Encrypted Key Handling**: Since the private key was generated with AES-128 protection, the `PEM_read_PrivateKey` function automatically detects the encryption and triggers a secure prompt in the terminal for the user's passphrase.
*   **Security Insight**: The passphrase is never stored in the source code or provided as a command-line argument, preventing sensitive data from leaking into process lists or history files.

### 2. Digital Envelope Parsing
The recipient reads the `.enc` file sequentially, reversing the structure established by the sender.
*   **Metadata Extraction**: The program first reads the 32-bit integers representing the encrypted key length and IV length.
*   **Dynamic Buffer Allocation**: Using these lengths and the total file size, the program calculates the precise boundaries for the encrypted key, the IV, and the ciphertext, allocating memory accordingly.

### 3. Envelope Opening (`EVP_OpenInit`)
The transition from asymmetric to symmetric decryption is handled by `EVP_OpenInit`.
*   **Asymmetric Recovery**: This function uses the loaded RSA private key to decrypt the "wrapped" symmetric key.
*   **Symmetric Context Setup**: Once the original **AES-128-CBC** session key is recovered, the function initializes the internal cryptographic context (`EVP_CIPHER_CTX`), preparing it for the high-speed decryption of the bulk data.

### 4. Data Recovery and Padding Validation
The bulk data is processed through `EVP_OpenUpdate` and finalized with `EVP_OpenFinal`.
*   **Padding Integrity**: The `EVP_OpenFinal` call is the most critical step for verification. It checks and strips the **PKCS#7 padding**. If an incorrect passphrase was provided for the private key, the resulting recovered session key will be "garbage," causing the padding validation to fail and the program to stop before outputting corrupted data.



## 🧠 Engineering Insights: Under the Hood

Beyond the basic implementation of cryptographic functions, this project focuses on **Defensive Programming** and **Memory Safety**, which are critical when handling sensitive information like encryption keys and plaintexts.

### 1. Data Sanitization and Memory Safety
In a high-security context, simply freeing memory is insufficient. When a buffer containing a plaintext or a symmetric key is deallocated, the data may remain physically present in the RAM until that block is overwritten by another process.
*   **The Solution**: We utilized `memset(buffer, 0, size)` to zero out all sensitive buffers (including the plaintext and the symmetric key) immediately after their use and before calling `delete[]`. 
*   **Context Cleanup**: We ensured that `EVP_CIPHER_CTX_free` and `EVP_PKEY_free` were called as soon as the operations were completed to minimize the "exposure window" of the cryptographic state in memory.

### 2. Defensive Programming: Integer Overflow Prevention
Handling file I/O requires careful consideration of data types. 
*   **The Risk**: When reading a file size using `ftell()` or calculating lengths for buffer allocation, there is a theoretical risk of **Integer Overflow** if the file size plus the cipher block size exceeds the capacity of a standard `int`.
*   **The Mitigation**: A specific check was implemented to compare the input size against `INT_MAX`. If the file is too large to be safely processed within the limits of the allocated buffers, the program terminates gracefully with an error message rather than proceeding with a corrupted memory state.

### 3. Binary Consistency and Padding
A common challenge in Digital Envelope implementations is ensuring that the recipient can perfectly reconstruct the data.
*   **Strict Sequencing**: By writing the lengths of the Encrypted Key and IV as fixed-size integers at the beginning of the file, we created a self-describing binary format that avoids the need for brittle delimiters.
*   **Padding Awareness**: We accounted for the **AES Block Size** (16 bytes) during allocation. Since `EVP_SealFinal` can add up to one full block of padding to satisfy the CBC requirements, our buffers were allocated with an extra `EVP_CIPHER_block_size` to prevent heap overflows during the finalization step.



## 🛠️ How to Reproduce

To test this implementation, ensure you have the OpenSSL development libraries installed on a Linux/Unix environment.

### 1. Build the Project
Utilize the provided `Makefile` to compile both applications and link the necessary cryptographic libraries (`-lssl -lcrypto`).

```bash
# Clone the repository
git clone https://github.com/Giovanni-Del-Bianco/Secure-Hybrid-Encryption-Digital-Envelope.git
cd Secure-Hybrid-Encryption-Digital-Envelope

# Compile 
make
```

### 2. Establish the PKI

Generate the 2048-bit RSA key pair. Remember the passphrase used for the private key.

```bash
# Generate encrypted private key
openssl genrsa -aes128 -out private_key.pem 2048

# Extract public key
openssl rsa -in private_key.pem -pubout -out public_key.pem
```

### 3. Seal a File

Run the `seal` program to create the Digital Envelope.

```bash
./seal
# Input: public_key.pem
# Input: your_message.txt
```

This generates `your_message.txt.enc`.

### 4. Open the Envelope

Run the `open` program to recover the original content.

```bash
./open
# Input: private_key.pem (You will be prompted for the passphrase)
# Input: your_message.txt.enc
```

The recovered data is saved as `your_message.txt.enc.dec`.

### 5. Verify Integrity

Compare the original file with the decrypted one to confirm a bit-perfect recovery.

```bash
diff your_message.txt your_message.txt.enc.dec
```


## 🏆 Key Takeaways

Through the development of this project, I have deepened my understanding of several core cybersecurity and software engineering principles:

* **High-Level API Proficiency**: Learned to navigate the OpenSSL **EVP layer**, understanding how it abstracts complex cryptographic operations into a manageable "Envelope" workflow.
* **Hybrid System Design**: Gained hands-on experience in solving the "Key Distribution Problem" by orchestrating RSA and AES-128 algorithms to work in tandem.
* **Security Hygiene & Memory Safety**: Developed a "Defensive Programming" mindset by implementing mandatory buffer sanitization (`memset`) and protecting sensitive keys at rest with passphrases.
* **Protocol Persistence**: Designed and implemented a custom binary structure for persistent storage of cryptographic metadata, ensuring interoperability between the sender and recipient.


## 📜 License
This project is released under the MIT License.