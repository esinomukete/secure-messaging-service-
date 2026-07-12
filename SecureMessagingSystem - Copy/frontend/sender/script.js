/**
 * Sender Frontend Script - Phase 6 Integration
 * Connects to C++ backend with AES-256 encryption
 */

// ========== Configuration ==========
const BACKEND_URL = 'http://localhost:8081';
let messageCounter = 0;
let encryptedCounter = 0;
let pollingInterval = null;
let lastMessageId = 0;

// ========== DOM Elements ==========
const messageInput = document.getElementById('messageInput');
const sendBtn = document.getElementById('sendBtn');
const messagesContainer = document.getElementById('messagesContainer');
const clearChatBtn = document.getElementById('clearChatBtn');
const refreshStatusBtn = document.getElementById('refreshStatusBtn');
const backendStatus = document.getElementById('backendStatus');
const msgCount = document.getElementById('msgCount');
const encryptedCount = document.getElementById('encryptedCount');
const charCount = document.getElementById('charCount');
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
                            '#ffbb33';
    
    toastMessage.textContent = message;
    toast.classList.add('show');
    
    setTimeout(() => {
        toast.classList.remove('show');
    }, 3000);
}

function updateCharCount() {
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

function escapeHtml(str) {
    const div = document.createElement('div');
    div.textContent = str;
    return div.innerHTML;
}

function addMessageToChat(text, type = 'sent', key = '', iv = '') {
    const welcomeMsg = messagesContainer.querySelector('.welcome-message');
    if (welcomeMsg && messageCounter === 0 && type === 'sent') {
        welcomeMsg.remove();
    }
    
    const messageDiv = document.createElement('div');
    messageDiv.className = `message ${type}`;
    
    const time = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
    
    const keyButtonHtml = (type === 'sent' && key) ? `
        <button class="view-key-btn" onclick="openKeyModal('${key}', '${iv}')">
            <i class="fas fa-key"></i> View Key
        </button>
    ` : '';
    
    messageDiv.innerHTML = `
        <div class="message-bubble">
            <div class="message-text">${escapeHtml(text)}</div>
            ${keyButtonHtml}
            <div class="message-time">
                <i class="fas fa-clock"></i>
                <span>${time}</span>
                ${type === 'sent' ? '<i class="fas fa-check-double"></i>' : ''}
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
        
        if (!response.ok) return;
        
        const result = await response.json();
        
        if (result.status === 'success' && result.messages && result.messages.length > 0) {
            for (const msg of result.messages) {
                const messageDiv = document.createElement('div');
                messageDiv.className = 'message received';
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
                        </div>
                    </div>
                `;
                messagesContainer.appendChild(messageDiv);
                messagesContainer.scrollTop = messagesContainer.scrollHeight;
                
                if (msg.id > lastMessageId) lastMessageId = msg.id;
                showToast('New reply received!', 'info');
            }
        }
    } catch (error) {
        console.error('Polling error:', error);
    }
}

function startPolling() {
    if (pollingInterval) clearInterval(pollingInterval);
    pollingInterval = setInterval(pollForMessages, 2000);
}

function stopPolling() {
    if (pollingInterval) {
        clearInterval(pollingInterval);
        pollingInterval = null;
    }
}

async function sendMessage(plaintext) {
    if (!plaintext.trim()) {
        showToast('Please enter a message', 'warning');
        return false;
    }
    
    const isConnected = await checkBackendStatus();
    if (!isConnected) {
        showToast('Backend not connected. Please start sender_backend.exe', 'error');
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
            messageCounter++;
            encryptedCounter++;
            msgCount.textContent = messageCounter;
            encryptedCount.textContent = encryptedCounter;
            
            addMessageToChat(plaintext, 'sent', result.key, result.iv);
            messageInput.value = '';
            updateCharCount();
            
            showToast('✓ AES-256 Encrypted & Sent Securely!', 'success');
            
            console.log('[SECURITY] Message encrypted with AES-256');
            console.log('[SECURITY] Only ciphertext sent over network');
            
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

function clearChat() {
    messagesContainer.innerHTML = `
        <div class="welcome-message">
            <i class="fas fa-lock-shield"></i>
            <h3>AES-256 Secure Messaging Active</h3>
            <p>Messages are encrypted with AES-256-CBC before transmission</p>
            <p class="small">Only ciphertext travels through the network</p>
            <p class="small">OpenSSL encryption engine active</p>
        </div>
    `;
    messageCounter = 0;
    encryptedCounter = 0;
    msgCount.textContent = '0';
    encryptedCount.textContent = '0';
    showToast('Chat cleared', 'info');
}

// ========== Event Listeners ==========
sendBtn.addEventListener('click', () => {
    const message = messageInput.value.trim();
    if (message) sendMessage(message);
    else showToast('Please type a message', 'warning');
});

messageInput.addEventListener('keypress', (e) => {
    if (e.key === 'Enter' && !e.shiftKey) {
        e.preventDefault();
        const message = messageInput.value.trim();
        if (message) sendMessage(message);
    }
});

messageInput.addEventListener('input', updateCharCount);
clearChatBtn.addEventListener('click', clearChat);
refreshStatusBtn.addEventListener('click', async () => {
    await checkBackendStatus();
    showToast('Status refreshed', 'info');
});

// ========== Key Modal Logic ==========
const keyModal = document.getElementById('keyModal');
const closeModal = document.getElementById('closeModal');
const modalKey = document.getElementById('modalKey');
const modalIV = document.getElementById('modalIV');
const copyKeyBtn = document.getElementById('copyKeyBtn');
const copyIVBtn = document.getElementById('copyIVBtn');

function openKeyModal(key, iv) {
    modalKey.textContent = key;
    modalIV.textContent = iv;
    keyModal.classList.add('show');
}

closeModal.addEventListener('click', () => {
    keyModal.classList.remove('show');
});

window.addEventListener('click', (e) => {
    if (e.target === keyModal) {
        keyModal.classList.remove('show');
    }
});

copyKeyBtn.addEventListener('click', () => {
    navigator.clipboard.writeText(modalKey.textContent);
    showToast('Key copied to clipboard!', 'success');
});

copyIVBtn.addEventListener('click', () => {
    navigator.clipboard.writeText(modalIV.textContent);
    showToast('IV copied to clipboard!', 'success');
});

// ========== Initialization ==========
async function init() {
    console.log('[INIT] Secure Messenger - Sender Mode (AES-256 Active)');
    console.log('[INIT] Backend URL:', BACKEND_URL);
    console.log('[INIT] Encryption: AES-256-CBC (OpenSSL)');
    
    await checkBackendStatus();
    messageInput.focus();
    updateCharCount();
    
    
    setInterval(checkBackendStatus, 30000);
    startPolling();
    showToast('Secure messenger ready. AES-256 encryption active.', 'success');
}

init();
window.addEventListener('beforeunload', () => stopPolling());