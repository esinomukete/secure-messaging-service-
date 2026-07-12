# Secure Messaging System - Test Cases

## TEST CASE 1: Basic Message Transmission

| Test ID | TC-001 |
|---------|--------|
| **Test Name** | Send single message from sender to receiver |
| **Preconditions** | Both backends running, frontends open |
| **Steps** | 1. Type "Hello World" in sender frontend<br>2. Click Send button<br>3. Observe receiver frontend |
| **Expected Result** | Message appears in receiver chat within 2 seconds |
| **Security Check** | Only ciphertext in TCP transmission |

---

## TEST CASE 2: AES-256 Key Generation

| Test ID | TC-002 |
|---------|--------|
| **Test Name** | Verify random AES key generation |
| **Preconditions** | Sender backend running |
| **Steps** | 1. Send message "Test1"<br>2. Note AES key from console<br>3. Send message "Test2"<br>4. Compare keys |
| **Expected Result** | Keys are different for each message |
| **Security Check** | Keys are 64 hex characters (32 bytes) |

---

## TEST CASE 3: Ciphertext Only Transmission

| Test ID | TC-003 |
|---------|--------|
| **Test Name** | Verify network only transmits ciphertext |
| **Preconditions** | Wireshark or network monitor available |
| **Steps** | 1. Start network capture on port 9090<br>2. Send message "Secret Message"<br>3. Analyze captured packets |
| **Expected Result** | Plaintext "Secret Message" NOT visible in capture |
| **Security Check** | Only Base64 ciphertext in TCP payload |

---

## TEST CASE 4: Long Message Handling

| Test ID | TC-004 |
|---------|--------|
| **Test Name** | Send a long message (500 characters) |
| **Preconditions** | Both backends running |
| **Steps** | 1. Type/paste 500 character message<br>2. Send message<br>3. Verify reception |
| **Expected Result** | Complete message received without truncation |
| **Security Check** | Padding handled correctly |

---

## TEST CASE 5: Special Characters

| Test ID | TC-005 |
|---------|--------|
| **Test Name** | Send message with special characters |
| **Preconditions** | Both backends running |
| **Steps** | Send: "Hello! @#$%^&*()_+{}|:<>?~`" |
| **Expected Result** | Exact special characters preserved |
| **Security Check** | No XSS or encoding issues |

---

## TEST CASE 6: Unicode/Emoji Support

| Test ID | TC-006 |
|---------|--------|
| **Test Name** | Send Unicode and emoji characters |
| **Preconditions** | Both backends running |
| **Steps** | Send: "Hello 世界 🌍😊" |
| **Expected Result** | Unicode characters preserved |
| **Security Check** | UTF-8 handling works |

---

## TEST CASE 7: Backend Disconnection Recovery

| Test ID | TC-007 |
|---------|--------|
| **Test Name** | Recover from backend disconnection |
| **Preconditions** | Sender backend running, receiver NOT running |
| **Steps** | 1. Try to send message<br>2. Start receiver backend<br>3. Send again |
| **Expected Result** | Error message first, success second |
| **Security Check** | Proper error handling |

---

## TEST CASE 8: Concurrent Messages

| Test ID | TC-008 |
|---------|--------|
| **Test Name** | Send multiple messages rapidly |
| **Preconditions** | Both backends running |
| **Steps** | 1. Send 10 messages quickly<br>2. Check order |
| **Expected Result** | All messages received in correct order |
| **Security Check** | No message mixing or loss |

---

## TEST CASE 9: Security Monitor Logging

| Test ID | TC-009 |
|---------|--------|
| **Test Name** | Verify security log file creation |
| **Preconditions** | Backends running |
| **Steps** | 1. Send 3 messages<br>2. Check folder for .log file |
| **Expected Result** | security_audit_*.log created with entries |
| **Security Check** | All security events logged |

---

## TEST CASE 10: IV Uniqueness

| Test ID | TC-010 |
|---------|--------|
| **Test Name** | Verify unique IV for identical messages |
| **Preconditions** | Sender backend running |
| **Steps** | 1. Send "Same Message" twice<br>2. Compare ciphertexts |
| **Expected Result** | Different ciphertexts despite same plaintext |
| **Security Check** | CBC mode with unique IV prevents pattern detection |