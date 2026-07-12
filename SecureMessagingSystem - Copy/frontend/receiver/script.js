/**
 * Receiver Frontend Script - Phase 6 Integration
 * Polls backend for decrypted messages
 */

// ========== Configuration ==========
const BACKEND_URL = 'http://localhost:8082';
let messageCounter = 0;
let decryptedCounter = 0;
let pollingInterval = null;
let lastMessageId = 0;

// ========== DOM Elements ==========
const messagesContainer = document.getElementById('messagesContainer');
const clearChatBtn = document.getElementById('clearChatBtn');
const messageInput = document.getElementById('messageInput');
const sendBtn = document.getElementById('sendBtn');
const charCount = document.getElementById('charCount');
const refreshStatusBtn = document.getElementById('refreshStatusBtn');
const backendStatus = document.getElementById('backendStatus');
const msgCount = document.getElementById('msgCount');
const decryptedCount = document.getElementById('decryptedCount');
const toast = document.getElementById('toast');

// ========== Utility Functions ==========

function showToast(message, type = 'success') {
    const toastIcon = toast.querySelector('i');
    const toastMessage = document.getElementById('toastMessage');
    
    toastIcon.className = type === 'success' ? 'fas fa-check-circle' : 
                         type === 'error' ? 'fas fa-exclamation-circle' : 
                         'fas fa-info-circle';
    
    toastIcon.style.color = type === 'success' ? '#00c851' : 
                            type === 'error' ? '#ff4444' : 
                            '#34B7F1';
    
    toastMessage.textContent = message;
    toast.classList.add('show');
    
    setTimeout(() => {
        toast.classList.remove('show');
    }, 3000);
}

function escapeHtml(str) {
    const div = document.createElement('div');
    div.textContent = str;
    return div.innerHTML;
}

function updateCharCount() {
    if (!messageInput) return;
    const count = messageInput.value.length;
    charCount.textContent = `${count}/500`;
    
    if (count > 450) {
        charCount.style.color = '#ffbb33';
    } else if (count > 480) {
        charCount.style.color = '#ff4444';
    } else {
        charCount.style.color = '#a0a0a0';
    }
}

function addMessageToChat(msg) {
    const welcomeMsg = messagesContainer.querySelector('.welcome-message');
    if (welcomeMsg && messageCounter === 0) {
        welcomeMsg.remove();
    }
    
    const messageDiv = document.createElement('div');
    messageDiv.className = 'message received';
    messageDiv.setAttribute('data-message-id', msg.id);
    
    const time = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
    
    const keyButtonHtml = (msg.key) ? `
        <button class="view-key-btn" onclick="openKeyModal('${msg.key}', '${msg.iv}')">
            <i class="fas fa-key"></i> View Key
        </button>
    ` : '';
    
    messageDiv.innerHTML = `
        <div class="message-bubble">
            <div class="message-text">${escapeHtml(msg.plaintext)}</div>
            ${keyButtonHtml}
            <div class="message-time">
                <i class="fas fa-clock"></i>
                <span>${time}</span>
                <i class="fas fa-check-double" style="color: #34B7F1;"></i>
                <i class="fas fa-lock" style="font-size: 8px; margin-left: 4px;"></i>
            </div>
        </div>
    `;
    
    messagesContainer.appendChild(messageDiv);
    messagesContainer.scrollTop = messagesContainer.scrollHeight;
}

async function checkBackendStatus() {
    try {
        const response = await fetch(`${BACKEND_URL}/health`, {
            method: 'GET',
            headers: { 'Content-Type': 'application/json' }
        });
        
        if (response.ok) {
            backendStatus.textContent = 'Connected';
            backendStatus.style.color = '#00c851';
            return true;
        } else {
            throw new Error('Backend not responding');
        }
    } catch (error) {
        console.error('Backend connection error:', error);
        backendStatus.textContent = 'Disconnected';
        backendStatus.style.color = '#ff4444';
        return false;
    }
}

async function pollForMessages() {
    try {
        const response = await fetch(`${BACKEND_URL}/messages?lastId=${lastMessageId}`, {
            method: 'GET',
            headers: { 'Content-Type': 'application/json' }
        });
        
        if (!response.ok) throw new Error('Failed to fetch messages');
        
        const result = await response.json();
        
        if (result.status === 'success' && result.messages && result.messages.length > 0) {
            for (const msg of result.messages) {
                addMessageToChat(msg);
                
                messageCounter++;
                decryptedCounter++;
                msgCount.textContent = messageCounter;
                decryptedCount.textContent = decryptedCounter;
                
                if (msg.id > lastMessageId) lastMessageId = msg.id;
                
                showToast(`New secure message: ${msg.plaintext.substring(0, 30)}${msg.plaintext.length > 30 ? '...' : ''}`, 'info');
                
                console.log('[SECURITY] Message decrypted with AES-256');
                console.log(`[SECURITY] Plaintext: ${msg.plaintext}`);
                console.log('[SECURITY] Ciphertext processed by backend only');
            }
        }
    } catch (error) {
        console.error('Polling error:', error);
    }
}

function clearChat() {
    messagesContainer.innerHTML = `
        <div class="welcome-message">
            <i class="fas fa-shield-haltered"></i>
            <h3>AES-256 Decryption Active</h3>
            <p>Decrypted messages will appear here</p>
            <p class="small">Only plaintext is displayed - ciphertext never reaches frontend</p>
            <p class="small">OpenSSL decryption engine active</p>
        </div>
    `;
    messageCounter = 0;
    decryptedCounter = 0;
    msgCount.textContent = '0';
    decryptedCount.textContent = '0';
    showToast('Chat cleared', 'info');
}

function startPolling() {
    if (pollingInterval) clearInterval(pollingInterval);
    pollingInterval = setInterval(pollForMessages, 2000);
    console.log('[INIT] Polling for messages every 2 seconds');
}

function stopPolling() {
    if (pollingInterval) {
        clearInterval(pollingInterval);
        pollingInterval = null;
    }
}

// ========== Event Listeners ==========
if (sendBtn) {
    sendBtn.addEventListener('click', () => {
        const message = messageInput.value.trim();
        if (message) sendMessage(message);
        else showToast('Please type a message', 'warning');
    });
}

if (messageInput) {
    messageInput.addEventListener('keypress', (e) => {
        if (e.key === 'Enter' && !e.shiftKey) {
            e.preventDefault();
            const message = messageInput.value.trim();
            if (message) sendMessage(message);
        }
    });
    messageInput.addEventListener('input', updateCharCount);
}

async function sendMessage(plaintext) {
    if (!plaintext.trim()) return false;
    
    const isConnected = await checkBackendStatus();
    if (!isConnected) {
        showToast('Backend not connected.', 'error');
        return false;
    }
    
    const originalBtnText = sendBtn.innerHTML;
    sendBtn.innerHTML = '<i class="fas fa-spinner fa-spin"></i> Encrypting...';
    sendBtn.disabled = true;
    messageInput.disabled = true;
    
    try {
        const requestBody = { message: plaintext };
        const response = await fetch(`${BACKEND_URL}/send`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(requestBody)
        });
        const result = await response.json();
        
        if (response.ok && result.status === 'success') {
            const time = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
            const messageDiv = document.createElement('div');
            messageDiv.className = 'message sent';
            
            const keyButtonHtml = (result.key) ? `
                <button class="view-key-btn" onclick="openKeyModal('${result.key}', '${result.iv}')">
                    <i class="fas fa-key"></i> View Key
                </button>
            ` : '';
            
            messageDiv.innerHTML = `
                <div class="message-bubble">
                    <div class="message-text">${escapeHtml(plaintext)}</div>
                    ${keyButtonHtml}
                    <div class="message-time">
                        <i class="fas fa-clock"></i>
                        <span>${time}</span>
                        <i class="fas fa-check-double" style="color: #34B7F1;"></i>
                    </div>
                </div>
            `;
            messagesContainer.appendChild(messageDiv);
            messagesContainer.scrollTop = messagesContainer.scrollHeight;
            
            messageInput.value = '';
            updateCharCount();
            showToast('Reply Sent!', 'success');
            return true;
        } else {
            throw new Error(result.message || 'Failed to send');
        }
    } catch (error) {
        console.error('Send error:', error);
        showToast(`Failed: ${error.message}`, 'error');
        return false;
    } finally {
        sendBtn.innerHTML = originalBtnText;
        sendBtn.disabled = false;
        messageInput.disabled = false;
        messageInput.focus();
    }
}

clearChatBtn.addEventListener('click', clearChat);
refreshStatusBtn.addEventListener('click', async () => {
    await checkBackendStatus();
    await pollForMessages();
    showToast('Status refreshed', 'info');
});

// ========== Key Modal Logic ==========
const keyModal = document.getElementById('keyModal');
const closeModal = document.getElementById('closeModal');
const modalKey = document.getElementById('modalKey');
const modalIV = document.getElementById('modalIV');
const copyKeyBtn = document.getElementById('copyKeyBtn');
const copyIVBtn = document.getElementById('copyIVBtn');

window.openKeyModal = function(key, iv) {
    if(modalKey) modalKey.textContent = key;
    if(modalIV) modalIV.textContent = iv;
    if(keyModal) keyModal.classList.add('show');
};

if (closeModal) {
    closeModal.addEventListener('click', () => {
        keyModal.classList.remove('show');
    });
}

window.addEventListener('click', (e) => {
    if (keyModal && e.target === keyModal) {
        keyModal.classList.remove('show');
    }
});

if (copyKeyBtn) {
    copyKeyBtn.addEventListener('click', () => {
        navigator.clipboard.writeText(modalKey.textContent);
        showToast('Key copied to clipboard!', 'success');
    });
}

if (copyIVBtn) {
    copyIVBtn.addEventListener('click', () => {
        navigator.clipboard.writeText(modalIV.textContent);
        showToast('IV copied to clipboard!', 'success');
    });
}

// ========== Initialization ==========
async function init() {
    console.log('[INIT] Secure Messenger - Receiver Mode (AES-256 Active)');
    console.log('[INIT] Backend URL:', BACKEND_URL);
    console.log('[INIT] Security: Only plaintext displayed');
    console.log('[INIT] Ciphertext processed by OpenSSL backend');
    
    const connected = await checkBackendStatus();
    
    if (connected) {
        startPolling();
        await pollForMessages();
        showToast('Receiver ready. AES-256 decryption active.', 'success');
    } else {
        showToast('Backend not connected. Please start receiver_backend.exe', 'error');
        const retryInterval = setInterval(async () => {
            const connected = await checkBackendStatus();
            if (connected) {
                clearInterval(retryInterval);
                startPolling();
                await pollForMessages();
                showToast('Backend connected! Ready to receive.', 'success');
            }
        }, 10000);
    }
    
    setInterval(checkBackendStatus, 30000);
}

init();
window.addEventListener('beforeunload', () => stopPolling());