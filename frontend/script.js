const socket = io('http://localhost:8000');

// UI Elements
const consoleOutput = document.getElementById('console-output');
const voterInput = document.getElementById('voter-id');
const btnSearch = document.getElementById('btn-search');
const btnVerify = document.getElementById('btn-verify');
const btnClear = document.getElementById('btn-clear');
const statusBadge = document.getElementById('status-badge');
const statusText = statusBadge.querySelector('.status-text');
const detailsCard = document.getElementById('voter-details-card');

// Detail fields
const detName = document.getElementById('det-name');
const detCitizenship = document.getElementById('det-citizenship');
const detParents = document.getElementById('det-parents');
const detAddress = document.getElementById('det-address');
const idBadge = document.getElementById('voter-id-badge');

let currentVoterId = null;

// Socket event listeners
socket.on('connect', () => {
    addLog('सर्भरसँग जडान भयो', 'success'); // Connected to server
    updateConnectionStatus(true, 'अनलाइन (Online)');
});

socket.on('disconnect', () => {
    addLog('सर्भरसँगको जडान टुट्यो', 'error'); // Disconnected from server
    updateConnectionStatus(false, 'अफलाइन (Offline)');
});

socket.on('status', (data) => {
    if (data.connected) {
        addLog('ESP32 सँग सम्पर्क स्थापित भयो', 'success'); // ESP32 Communication Established
        updateConnectionStatus(true, 'अनलाइन (Online)');
    } else {
        addLog('ESP32 जडानको प्रतीक्षा गर्दै...', 'system'); // Waiting for ESP32...
        updateConnectionStatus(false, 'ESP32 को प्रतीक्षामा');
    }
});

socket.on('serial_data', (data) => {
    const message = data.data;
    let type = 'serial';
    if (message.includes('✅')) type = 'success';
    if (message.includes('❌')) type = 'error';
    if (message.includes('🔎') || message.includes('🗳')) type = 'voter';
    addLog(message, type);
});

// Search Logic
btnSearch.addEventListener('click', searchVoter);
voterInput.addEventListener('keypress', (e) => {
    if (e.key === 'Enter') searchVoter();
});

function searchVoter() {
    const id = voterInput.value.trim();
    if (!id) return;

    socket.emit('search_voter', { voter_id: id }, (response) => {
        if (response.status === 'success') {
            displayVoter(response.voter);
            addLog(`मतदाता भेटियो: ${id}`, 'voter'); // Voter found
        } else {
            addLog(`त्रुटि: ${id} भेटिएन`, 'error'); // Voter not found
            detailsCard.classList.add('hidden');
        }
    });
}

function displayVoter(voter) {
    currentVoterId = voter.voter_id;
    idBadge.innerText = `#${voter.voter_id}`;
    detName.innerText = voter.name;
    detCitizenship.innerText = voter.citizenship_no;
    detParents.innerText = voter.parents_name;
    detAddress.innerText = voter.address;

    detailsCard.classList.remove('hidden');
}

// Verify & Send Logic
btnVerify.addEventListener('click', () => {
    if (!currentVoterId) return;

    addLog(`ID ${currentVoterId} लाई पुष्टि गर्दै...`, 'system'); // Verifying ID...

    socket.emit('send_voter_id', { voter_id: currentVoterId }, (response) => {
        if (response && response.status === 'error') {
            addLog('ESP32 सँग जडान भएको छैन', 'error'); // Not connected to ESP32
        } else {
            addLog(`ID ${currentVoterId} सफलतापूर्वक ESP32 मा पठाइयो!`, 'success'); // Sent to ESP32 successfully
            detailsCard.classList.add('hidden');
            voterInput.value = '';
            currentVoterId = null;
        }
    });
});

btnClear.addEventListener('click', () => {
    consoleOutput.innerHTML = '';
    addLog('लग सफा गरियो', 'system'); // Logs cleared
});

function addLog(message, type = 'serial') {
    const line = document.createElement('div');
    line.className = `log-line ${type}`;
    const now = new Date();
    const timeStr = now.toLocaleTimeString([], { hour12: false, hour: '2-digit', minute: '2-digit', second: '2-digit' });
    line.innerHTML = `<span style="color: #475569; margin-right: 8px;">[${timeStr}]</span> ${message}`;
    consoleOutput.appendChild(line);
    consoleOutput.scrollTop = consoleOutput.scrollHeight;
}

function updateConnectionStatus(isOnline, customText = null) {
    if (isOnline) {
        statusBadge.className = 'status online';
        statusText.innerText = customText || 'अनलाइन';
    } else {
        statusBadge.className = 'status offline';
        statusText.innerText = customText || 'अफलाइन';
    }
}
