/*
  web/web_styles.h
  CSS embebido: tema oscuro con glassmorphism.
*/

#ifndef CENTINELA_WEB_STYLES_H
#define CENTINELA_WEB_STYLES_H

#include <Arduino.h>

const char STYLES_CSS[] PROGMEM = R"rawliteral(
:root {
  --bg: #0f1115;
  --card: rgba(30, 33, 40, 0.85);
  --accent: #3b82f6;
  --accent-hover: #2563eb;
  --text: #e5e7eb;
  --muted: #9ca3af;
  --danger: #ef4444;
  --success: #22c55e;
  --warning: #f59e0b;
  --border: rgba(255, 255, 255, 0.1);
}

* { box-sizing: border-box; }

body {
  margin: 0;
  font-family: system-ui, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
  background: var(--bg);
  color: var(--text);
  min-height: 100vh;
}

.login-container {
  display: flex;
  align-items: center;
  justify-content: center;
  min-height: 100vh;
  padding: 1rem;
}

.card {
  background: var(--card);
  backdrop-filter: blur(12px);
  border: 1px solid var(--border);
  border-radius: 1rem;
  padding: 2rem;
  width: 100%;
  max-width: 360px;
  box-shadow: 0 10px 30px rgba(0, 0, 0, 0.4);
}

h1 { margin: 0 0 0.25rem; font-size: 1.5rem; }
.subtitle { color: var(--muted); margin: 0 0 1.5rem; }

label {
  display: block;
  margin: 0.75rem 0 0.25rem;
  font-size: 0.875rem;
  color: var(--muted);
}

input[type="text"],
input[type="password"] {
  width: 100%;
  padding: 0.6rem 0.75rem;
  border-radius: 0.5rem;
  border: 1px solid var(--border);
  background: rgba(0, 0, 0, 0.25);
  color: var(--text);
  font-size: 1rem;
}

button {
  width: 100%;
  margin-top: 1.25rem;
  padding: 0.7rem;
  border: none;
  border-radius: 0.5rem;
  background: var(--accent);
  color: white;
  font-weight: 600;
  cursor: pointer;
  transition: background 0.2s;
}

button:hover { background: var(--accent-hover); }

.error {
  color: var(--danger);
  font-size: 0.875rem;
  margin-top: 0.75rem;
}

.hidden { display: none !important; }

.top-bar {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 0.75rem 1rem;
  background: var(--card);
  border-bottom: 1px solid var(--border);
  position: sticky;
  top: 0;
  z-index: 10;
}

.brand { font-weight: 700; }

.status { display: flex; gap: 0.5rem; align-items: center; }

.badge {
  padding: 0.25rem 0.5rem;
  border-radius: 999px;
  font-size: 0.75rem;
  background: rgba(255, 255, 255, 0.1);
}

.badge.ok { background: rgba(34, 197, 94, 0.2); color: var(--success); }
.badge.warn { background: rgba(245, 158, 11, 0.2); color: var(--warning); }
.badge.err { background: rgba(239, 68, 68, 0.2); color: var(--danger); }

.btn-small {
  width: auto;
  margin: 0;
  padding: 0.35rem 0.75rem;
  font-size: 0.8rem;
}

.app-container {
  padding: 1rem;
  max-width: 1200px;
  margin: 0 auto;
}

.view h2 { margin-top: 0; }

.banner {
  background: rgba(245, 158, 11, 0.15);
  border: 1px solid rgba(245, 158, 11, 0.3);
  color: var(--warning);
  padding: 0.75rem 1rem;
  border-radius: 0.5rem;
  margin-bottom: 1rem;
}

.stream-wrapper {
  position: relative;
  background: #000;
  border-radius: 0.75rem;
  overflow: hidden;
  aspect-ratio: 4 / 3;
  display: flex;
  align-items: center;
  justify-content: center;
}

#stream {
  width: 100%;
  height: 100%;
  object-fit: contain;
}

.overlay {
  position: absolute;
  inset: 0;
  display: flex;
  align-items: center;
  justify-content: center;
  background: rgba(0, 0, 0, 0.6);
  color: var(--text);
}

.actions { margin-top: 1rem; }

@media (max-width: 640px) {
  .top-bar { flex-wrap: wrap; gap: 0.5rem; }
  .status { width: 100%; justify-content: flex-start; }
}
)rawliteral";

#endif // CENTINELA_WEB_STYLES_H
