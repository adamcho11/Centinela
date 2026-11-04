/*
  web/web_scripts.h
  JavaScript embebido: autenticacion, stream y estado.
*/

#ifndef CENTINELA_WEB_SCRIPTS_H
#define CENTINELA_WEB_SCRIPTS_H

#include <Arduino.h>

const char SCRIPTS_JS[] PROGMEM = R"rawliteral(
(function () {
  'use strict';

  const API = {
    base: '',
    stream: window.location.protocol + '//' + window.location.hostname + ':81/stream'
  };

  let csrfToken = '';
  let sessionTimer = null;
  let statusTimer = null;
  let idleTimer = null;
  let streamActive = false;
  let reconnectTimer = null;
  const STREAM_IDLE_TIMEOUT = 3 * 60 * 1000;

  // Wrapper de fetch con CSRF para peticiones mutantes.
  async function apiFetch(url, options = {}) {
    const opts = { ...options, credentials: 'same-origin' };
    if (opts.method && opts.method !== 'GET' && opts.method !== 'HEAD') {
      opts.headers = opts.headers || {};
      opts.headers['X-CSRF-Token'] = csrfToken;
    }
    const res = await fetch(url, opts);
    if (res.status === 401) {
      window.location.href = '/login';
      throw new Error('Sesion expirada');
    }
    return res;
  }

  async function fetchCsrf() {
    const res = await apiFetch('/api/session');
    if (res.ok) {
      const data = await res.json();
      csrfToken = data.csrf || '';
    }
  }

  async function logout() {
    try {
      await apiFetch('/logout', { method: 'POST' });
    } catch (e) {}
    window.location.href = '/login';
  }

  function show(id, visible) {
    const el = document.getElementById(id);
    if (!el) return;
    el.classList.toggle('hidden', !visible);
  }

  function startStream() {
    const img = document.getElementById('stream');
    if (!img) return;
    streamActive = true;
    show('stream-overlay', false);
    show('btn-reconnect', false);
    img.src = API.stream + '?token=' + encodeURIComponent(csrfToken) + '&_=' + Date.now();
  }

  function stopStream(reason) {
    const img = document.getElementById('stream');
    if (!img) return;
    streamActive = false;
    img.src = '';
    const overlay = document.getElementById('stream-overlay');
    if (overlay && reason) overlay.textContent = reason;
    show('stream-overlay', true);
    show('btn-reconnect', true);
  }

  function scheduleReconnect() {
    if (reconnectTimer) clearTimeout(reconnectTimer);
    reconnectTimer = setTimeout(() => {
      if (streamActive) startStream();
    }, 400);
  }

  function resetIdleTimer() {
    if (idleTimer) clearTimeout(idleTimer);
    idleTimer = setTimeout(() => {
      stopStream('Pausado por inactividad');
    }, STREAM_IDLE_TIMEOUT);
  }

  function setupStream() {
    const img = document.getElementById('stream');
    if (!img) return;

    document.body.addEventListener('pointerdown', resetIdleTimer);
    document.body.addEventListener('keydown', resetIdleTimer);

    img.addEventListener('error', () => {
      if (streamActive) scheduleReconnect();
    });

    const btnReconnect = document.getElementById('btn-reconnect');
    if (btnReconnect) {
      btnReconnect.addEventListener('click', () => {
        resetIdleTimer();
        startStream();
      });
    }

    resetIdleTimer();
    startStream();
  }

  async function fetchStatus() {
    try {
      const res = await apiFetch('/status');
      if (!res.ok) return;
      const data = await res.json();
      updateBadge('status-cam', data.camera ? 'ok' : 'err');
      updateBadge('status-sd', data.sd ? 'ok' : 'err');
      updateBadge('status-wifi', data.wifi ? 'ok' : 'warn');
    } catch (e) {}
  }

  function updateBadge(id, state) {
    const el = document.getElementById(id);
    if (!el) return;
    el.classList.remove('ok', 'warn', 'err');
    el.classList.add(state);
  }

  function setupLogin() {
    const form = document.getElementById('login-form');
    if (!form) return;

    const params = new URLSearchParams(window.location.search);
    const error = params.get('error');
    if (error === '1') {
      show('error', true);
    } else if (error === '2') {
      const errEl = document.getElementById('error');
      if (errEl) {
        errEl.textContent =
            'Demasiados intentos fallidos. Espera 5 minutos.';
      }
      show('error', true);
    }

    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      const btn = form.querySelector('button[type="submit"]');
      if (btn) btn.disabled = true;

      const body = new URLSearchParams(new FormData(form));
      try {
        const res = await fetch('/login', {
          method: 'POST',
          body: body,
          credentials: 'same-origin',
          headers: { 'X-Requested-With': 'XMLHttpRequest' }
        });
        const data = await res.json().catch(() => ({}));
        if (res.ok && data.success) {
          window.location.href = '/';
          return;
        }
        show('error', true);
      } catch (err) {
        show('error', true);
      } finally {
        if (btn) btn.disabled = false;
      }
    });
  }

  function setupPanel() {
    const logoutBtn = document.getElementById('logout-btn');
    if (logoutBtn) logoutBtn.addEventListener('click', logout);

    fetchCsrf().then(() => {
      setupStream();
      fetchStatus();
      statusTimer = setInterval(fetchStatus, 5000);
      sessionTimer = setInterval(fetchCsrf, 10000);
    });
  }

  function setupSetupWifi() {
    const form = document.getElementById('setup-form');
    const list = document.getElementById('network-list');
    if (!form) return;

    async function scan() {
      try {
        const res = await apiFetch('/api/scan');
        const networks = await res.json();
        if (!list) return;
        list.innerHTML = '';
        networks.forEach((n) => {
          const li = document.createElement('li');
          li.textContent = n.ssid + ' (' + n.rssi + ' dBm)';
          li.style.cursor = 'pointer';
          li.addEventListener('click', () => {
            document.getElementById('ssid').value = n.ssid;
          });
          list.appendChild(li);
        });
      } catch (e) {}
    }

    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      const ssid = document.getElementById('ssid').value;
      const pass = document.getElementById('pass').value;
      try {
        await apiFetch('/api/connect', {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: 'ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(pass)
        });
        alert('Conectando. Reinicia el dispositivo si es necesario.');
      } catch (err) {
        alert('Error al conectar');
      }
    });

    scan();
  }

  document.addEventListener('DOMContentLoaded', () => {
    if (document.getElementById('login-form')) setupLogin();
    if (document.getElementById('view-home')) setupPanel();
    if (document.getElementById('setup-form')) setupSetupWifi();
  });
})();
)rawliteral";

#endif // CENTINELA_WEB_SCRIPTS_H
