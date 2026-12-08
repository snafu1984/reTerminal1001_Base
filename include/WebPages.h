
#pragma once

#include <Arduino.h>

namespace WebPages {

    static const char SETUP_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#f3f0e9">
<title>snafu · setup</title>

<style>
:root {
    font-family: -apple-system, BlinkMacSystemFont, 'Inter',
                 'Segoe UI', sans-serif;
    color: #111;
    background: #f3f0e9;
}

* {
    box-sizing: border-box;
}

body {
    margin: 0;
    padding: 24px;
}

.wrap {
    max-width: 780px;
    margin: auto;
}

h1 {
    font-size: 44px;
    letter-spacing: -.06em;
    line-height: .9;
    margin: 0;
    font-weight: 800;
}

.sub {
    font-size: 13px;
    text-transform: uppercase;
    letter-spacing: .12em;
    color: #6a665f;
    margin: 10px 0 24px;
}

.card {
    background: #fffaf1;
    border: 1.5px solid #111;
    border-radius: 24px;
    padding: 18px;
    box-shadow: 4px 4px 0 #111;
}

h2 {
    font-size: 22px;
    letter-spacing: -.04em;
    margin: 0 0 14px;
}

label {
    display: block;
    font-size: 13px;
    font-weight: 650;
    margin-top: 10px;
}

input,
select {
    width: 100%;
    padding: 12px;
    border: 1px solid #111;
    border-radius: 12px;
    background: #fff;
    font: inherit;
    margin: 5px 0 12px;
}

button,
a {
    display: inline-flex;
    color: #111;
    text-decoration: none;
    border: 1px solid #111;
    border-radius: 999px;
    padding: 9px 14px;
    background: #f3f0e9;
    font: inherit;
    font-size: 13px;
    cursor: pointer;
}

button.primary {
    background: #111;
    color: white;
}

button:disabled {
    opacity: .5;
    cursor: wait;
}

.hint {
    font-size: 13px;
    line-height: 1.5;
    color: #6a665f;
}

.notice {
    margin-top: 14px;
    padding: 12px;
    border: 1px solid #d7d1c6;
    border-radius: 12px;
    background: #f8f5ee;
    font-size: 13px;
}

@media(max-width:520px) {
    body {
        padding: 16px;
    }

    h1 {
        font-size: 36px;
    }

    .card {
        border-radius: 20px;
    }
}
</style>
</head>

<body>
<div class="wrap">

    <h1>snafu<br>setup</h1>
    <div class="sub">wireless configuration</div>

    <section class="card">

        <h2>Wi-Fi network</h2>

        <p class="hint">
            Enter the network credentials. The device will restart
            its Wi-Fi connection after saving.
        </p>

        <form id="wifiForm">

            <label for="ssidSelect">
                Available Wi-Fi networks
            </label>

            <div style="display:flex;gap:8px;align-items:center">

                <select id="ssidSelect"
                        style="flex:1;min-width:0">
                    <option value="">Scanning networks…</option>
                </select>

                <button type="button"
                        id="scanButton"
                        onclick="scanNetworks()">
                    Scan
                </button>

            </div>

            <label for="ssid">Network name (SSID)</label>

            <input id="ssid"
                   name="ssid"
                   type="text"
                   maxlength="32"
                   placeholder="Select a network or enter SSID manually"
                   required>

            <label for="pass">Wi-Fi password</label>

            <input id="pass"
                   name="pass"
                   type="password"
                   maxlength="64">

            <button class="primary" type="submit">
                Save and connect
            </button>

        </form>

        <p class="hint" id="scanStatus">
            Select a detected network or enter its name manually.
            Hidden networks can be entered manually.
        </p>

        <p class="hint">
            If the device cannot connect, it starts its setup
            access point again.
        </p>

        <div id="message" class="notice" hidden></div>

    </section>

</div>

<script>

async function scanNetworks() {

    const select = document.getElementById('ssidSelect');
    const status = document.getElementById('scanStatus');
    const button = document.getElementById('scanButton');

    button.disabled = true;
    select.innerHTML = '<option value="">Scanning…</option>';

    status.textContent =
        'Searching for nearby Wi-Fi networks…';

    try {

        const response = await fetch('/api/wifi/scan');

        if (!response.ok) {
            throw new Error('Scan failed');
        }

        const networks = await response.json();

        select.innerHTML =
            '<option value="">Choose a Wi-Fi network…</option>';

        networks.forEach(network => {

            const option = document.createElement('option');

            option.value = network.ssid;

            option.textContent =
                network.ssid + ' (' +
                network.rssi + ' dBm · ' +
                (network.secure ? 'secured' : 'open') + ')';

            select.appendChild(option);

        });

        status.textContent = networks.length
            ? networks.length +
              ' network(s) found. Select one or enter an SSID manually.'
            : 'No networks found. Try again or enter the SSID manually.';

    } catch (error) {

        select.innerHTML =
            '<option value="">Could not scan networks</option>';

        status.textContent =
            'Wi-Fi scan failed. You can still enter the SSID manually.';

    } finally {

        button.disabled = false;

    }
}

document.getElementById('ssidSelect')
    .addEventListener('change', event => {

        if (event.target.value) {
            document.getElementById('ssid').value =
                event.target.value;
        }

    });

document.getElementById('wifiForm')
    .addEventListener('submit', async event => {

        event.preventDefault();

        const message = document.getElementById('message');
        const ssid = document.getElementById('ssid').value.trim();
        const pass = document.getElementById('pass').value;

        if (!ssid) {
            message.hidden = false;
            message.textContent = 'SSID must not be empty.';
            return;
        }

        const data = new URLSearchParams();
        data.append('ssid', ssid);
        data.append('pass', pass);

        message.hidden = false;
        message.textContent = 'Saving Wi-Fi settings…';

        try {

            const response = await fetch('/setup/save', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/x-www-form-urlencoded'
                },
                body: data
            });

            const result = await response.text();

            if (!response.ok) {
                throw new Error(result);
            }

            message.textContent =
                'Settings saved. Connecting to Wi-Fi…';

        } catch (error) {

            message.textContent =
                'Could not save settings: ' + error.message;

        }

    });

window.addEventListener('load', scanNetworks);

</script>

</body>
</html>
)HTML";

}

