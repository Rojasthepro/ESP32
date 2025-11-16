/*
 * ======================================================================
 * ARCHIVO:  web_page.h (v2.3 - Diseño "Sofisticado" Glassmorphism)
 * ======================================================================
 */

#ifndef WEB_PAGE_H
#define WEB_PAGE_H

#include <Arduino.h> // Necesario para PROGMEM

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es" data-theme="dark">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Dashboard ESP32</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        /*
         * ======================================================================
         * ESTILOS CSS
         * ======================================================================
         */

        /* Tema Oscuro (Predeterminado) */
        :root, [data-theme="dark"] {
            --color-bg: #0b0f19;
            --color-card-bg: rgba(17, 24, 39, 0.7); /* Fondo de tarjeta semi-transparente */
            --color-card-border: rgba(51, 65, 85, 0.7);
            --color-border: rgba(51, 65, 85, 0.5);
            --color-text: #e5e7eb;
            --color-text-muted: #9ca3af;
            --color-accent: #7c3aed;
            --color-accent-dim: rgba(124, 58, 237, 0.1);
            --color-green: #10b981;
            --color-red: #f43f5e;
            --color-yellow: #f59e0b;
        }
        
        /* (Opcional) Tema Claro */
        [data-theme="light"] {
            --color-bg: #f3f4f6;
            --color-card-bg: rgba(255, 255, 255, 0.7);
            --color-card-border: rgba(209, 213, 219, 0.7);
            --color-border: rgba(209, 213, 219, 0.5);
            --color-text: #1f2937;
            --color-text-muted: #4b5563;
            --color-accent: #7c3aed;
            --color-accent-dim: rgba(124, 58, 237, 0.1);
            --color-green: #059669;
            --color-red: #e11d48;
            --color-yellow: #d97706;
        }

        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }

        body {
            font-family: 'Inter', -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            background-color: var(--color-bg);
            background-image: radial-gradient(circle at 1px 1px, rgba(51, 65, 85, 0.5) 1px, transparent 0);
            background-size: 20px 20px;
            color: var(--color-text);
            padding: 24px;
        }

        .container {
            max-width: 1600px;
            margin: 0 auto;
        }

        /* Encabezado */
        header {
            display: flex;
            flex-wrap: wrap;
            justify-content: space-between;
            align-items: center;
            background-color: var(--color-card-bg);
            backdrop-filter: blur(10px);
            padding: 20px 24px;
            border-radius: 12px;
            border: 1px solid var(--color-card-border);
            margin-bottom: 24px;
            gap: 16px;
        }

        header h1 {
            font-size: 20px;
            font-weight: 600;
            display: flex;
            align-items: center;
            gap: 12px;
        }
        header h1 svg {
            width: 24px;
            height: 24px;
            color: var(--color-accent);
        }

        .header-controls {
            display: flex;
            align-items: center;
            gap: 16px;
        }

        #status {
            font-weight: 600;
            padding: 8px 16px;
            border-radius: 99px;
            font-size: 14px;
            transition: all 0.3s ease;
        }
        .status-connected { background-color: rgba(16, 185, 129, 0.1); color: var(--color-green); }
        .status-disconnected { background-color: rgba(244, 63, 94, 0.1); color: var(--color-red); }
        
        .pause-btn {
            background-color: var(--color-accent);
            color: white;
            border: none;
            padding: 8px 16px;
            border-radius: 99px;
            font-weight: 600;
            font-size: 14px;
            cursor: pointer;
            transition: all 0.3s ease;
        }
        .pause-btn:hover { opacity: 0.8; }
        .pause-btn.paused { background-color: var(--color-yellow); color: #0b0f19; }
        .pause-btn:disabled,
        .pause-btn.waiting {
            opacity: 0.6;
            cursor: not-allowed;
        }

        /* Títulos de Sección */
        .section-title {
            font-size: 16px;
            font-weight: 500;
            color: var(--color-text-muted);
            text-transform: uppercase;
            letter-spacing: 0.05em;
            margin: 32px 0 16px 0;
            padding-bottom: 8px;
            border-bottom: 1px solid var(--color-card-border);
        }

        /* Grid de Stats en Vivo */
        .stats-live-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
            gap: 24px;
        }

        /* Grid de Gráficos */
        .charts-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(350px, 1fr));
            gap: 24px;
        }

        .card {
            background-color: var(--color-card-bg);
            backdrop-filter: blur(10px);
            border: 1px solid var(--color-card-border);
            border-radius: 12px;
            padding: 24px;
            transition: all 0.3s ease;
        }
        .card:hover {
            border-color: rgba(124, 58, 237, 0.5); /* Acento en hover */
        }

        .card-title {
            font-size: 18px;
            font-weight: 600;
            margin-bottom: 20px;
            color: var(--color-text);
            display: flex;
            align-items: center;
            gap: 10px;
        }
        .card-title svg {
            width: 20px;
            height: 20px;
            color: var(--color-accent);
            opacity: 0.8;
        }
        
        .chart-container {
            position: relative;
            height: 250px;
        }

        /* Readouts (Valores en vivo) */
        .stats-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 16px;
            margin-top: 20px;
        }

        .stat-item {
            background-color: var(--color-bg);
            border: 1px solid var(--color-card-border);
            border-radius: 8px;
            padding: 16px;
        }

        .stat-label {
            font-size: 14px;
            color: var(--color-text-muted);
            margin-bottom: 8px;
        }

        .stat-value {
            font-size: 24px;
            font-weight: 700;
            color: var(--color-text);
        }
        .stat-value-small {
            font-size: 20px;
        }

    </style>
</head>
<body>

    <div class="container">
        <header>
            <h1>
                <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M5 3H19C19.5523 3 20 3.44772 20 4V20C20 20.5523 19.5523 21 19 21H5C4.44772 21 4 20.5523 4 20V4C4 3.44772 4.44772 3 5 3ZM6 5V19H18V5H6ZM10 7H14V9H10V7ZM10 10H14V12H10V10ZM10 13H14V15H10V13ZM7 7H9V9H7V7ZM7 10H9V12H7V10ZM7 13H9V15H7V13Z"></path></svg>
                Monitor de Infraestructura ESP32
            </h1>
            <div class="header-controls">
                <div id="status" class="status-disconnected">Conectando...</div>
                <button id="pauseButton" class="pause-btn">⏸ Pausar</button>
                <button id="wifiBtn" class="pause-btn" style="background-color: #10b981;">📶 WiFi</button>
            </div>
        </header>

        <h2 class="section-title">Estado en Vivo</h2>
        <div class="stats-live-grid">
            
            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M12 2C17.5228 2 22 6.47715 22 12C22 17.5228 17.5228 22 12 22C6.47715 22 2 17.5228 2 12C2 6.47715 6.47715 2 12 2ZM13 12H17V14H13V12ZM13 7H15V10H13V7ZM11 12V14H7V12H11ZM11 7V10H9V7H11Z"></path></svg>
                    Sistema
                </h2>
                <div class="stats-grid">
                    <div class="stat-item">
                        <div class="stat-label">Heap Libre</div>
                        <div class="stat-value" id="ramFree">-- KB</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">Uso CPU 1 (App)</div>
                        <div class="stat-value" id="cpuUsage">-- %</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">Uso CPU 0 (Sys)</div>
                        <div class="stat-value" id="cpuUsage0">-- %</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">Temp. CPU</div>
                        <div class="stat-value" id="cpuTemp">-- °C</div>
                    </div>
                </div>
            </div>

            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M18.3639 15.5355C17.2215 14.3931 16.5 12.756 16.5 11C16.5 7.41015 13.5899 4.5 10 4.5C6.41015 4.5 3.5 7.41015 3.5 11C3.5 12.756 2.77852 14.3931 1.63605 15.5355C0.493574 16.6779 1.01869 18.5 2.57143 18.5H17.4286C18.9813 18.5 19.5064 16.6779 18.3639 15.5355ZM10 2.5C14.6944 2.5 18.5 6.30558 18.5 11C18.5 13.0805 17.5615 15.0007 16.0355 16.364C15.4217 16.9113 15 17.674 15 18.5V19.5C15 20.0523 14.5523 20.5 14 20.5H6C5.44772 20.5 5 20.0523 5 19.5V18.5C5 17.674 4.57827 16.9113 3.96447 16.364C2.43853 15.0007 1.5 13.0805 1.5 11C1.5 6.30558 5.30558 2.5 10 2.5Z"></path></svg>
                    Ambiente (DHT22)
                </h2>
                <div class="stats-grid">
                    <div class="stat-item">
                        <div class="stat-label">Temperatura</div>
                        <div class="stat-value" id="dhtTemp">-- °C</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">Humedad</div>
                        <div class="stat-value" id="dhtHum">-- %</div>
                    </div>
                </div>
            </div>

            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M12 2C9.23858 2 7 4.23858 7 7V11C7 13.7614 9.23858 16 12 16C14.7614 16 17 13.7614 17 11V7C17 4.23858 14.7614 2 12 2ZM11 4H13V11H11V4ZM12 18C8.13401 18 5 14.866 5 11H3C3 15.4183 6.13 19.1451 10.25 19.8612V22H13.75V19.8612C17.87 19.1451 21 15.4183 21 11H19C19 14.866 15.866 18 12 18Z"></path></svg>
                    Calidad de Aire y UV
                </h2>
                <div class="stats-grid">
                    <div class="stat-item">
                        <div class="stat-label">MQ135 (Crudo)</div>
                        <div class="stat-value" id="mq135">--</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">GUVA (Crudo)</div>
                        <div class="stat-value" id="guva">--</div>
                    </div>
                </div>
            </div>
            
            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M19 21H5C4.44772 21 4 20.5523 4 20V3C4 2.44772 4.44772 2 5 2H19C19.5523 2 20 2.44772 20 3V20C20 20.5523 19.5523 21 19 21ZM6 4V19H18V4H6ZM8 6H16V8H8V6ZM8 9H16V11H8V9ZM8 12H13V14H8V12Z"></path></svg>
                    Estadísticas
                </h2>
                <div class="stats-grid">
                    <div class="stat-item">
                        <div class="stat-label">Uptime</div>
                        <div class="stat-value stat-value-small" id="uptime">-- s</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">WiFi RSSI</div>
                        <div class="stat-value stat-value-small" id="rssi">-- dBm</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">Errores DHT</div>
                        <div class="stat-value stat-value-small" id="dhtErrors">0</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-label">Estado</div>
                        <div class="stat-value stat-value-small" id="activeStatus">ACTIVO</div>
                    </div>
                </div>
            </div>

        </div> <h2 class="section-title">Gráficos de Historial</h2>
        
        <div class="charts-grid">
            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M3 3H11V11H3V3ZM5 5V9H9V5H5ZM3 13H11V21H3V13ZM5 15V19H9V15H5ZM13 3H21V11H13V3ZM15 5V9H19V5H15ZM13 13H21V21H13V13ZM15 15V19H19V15H15Z"></path></svg>
                    Memoria RAM (Heap Libre)
                </h2>
                <div class="chart-container">
                    <canvas id="ramChart"></canvas>
                </div>
            </div>

            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M12 2C17.5228 2 22 6.47715 22 12C22 17.5228 17.5228 22 12 22C6.47715 22 2 17.5228 2 12C2 6.47715 6.47715 2 12 2ZM13 12H17V14H13V12ZM13 7H15V10H13V7ZM11 12V14H7V12H11ZM11 7V10H9V7H11Z"></path></svg>
                    Uso de CPU (%)
                </h2>
                <div class="chart-container">
                    <canvas id="cpuChart"></canvas>
                </div>
            </div>

            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M12 20.0001C12.5523 20.0001 13 19.5524 13 19.0001V13.0001H15C15.5523 13.0001 16 12.5524 16 12.0001C16 11.4478 15.5523 11.0001 15 11.0001H13V5.00009C13 4.44781 12.5523 4.00009 12 4.00009C11.4477 4.00009 11 4.44781 11 5.00009V11.0001H9C8.44772 11.0001 8 11.4478 8 12.0001C8 12.5524 8.44772 13.0001 9 13.0001H11V19.0001C11 19.5524 11.4477 20.0001 12 20.0001ZM12 22.0001C17.5228 22.0001 22 17.5229 22 12.0001C22 6.4772 17.5228 2.00009 12 2.00009C6.47715 2.00009 2 6.4772 2 12.0001C2 17.5229 6.47715 22.0001 12 22.0001Z"></path></svg>
                    Temperatura (DHT22)
                </h2>
                <div class="chart-container">
                    <canvas id="dhtTempChart"></canvas>
                </div>
            </div>

            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M18.3639 15.5355C17.2215 14.3931 16.5 12.756 16.5 11C16.5 7.41015 13.5899 4.5 10 4.5C6.41015 4.5 3.5 7.41015 3.5 11C3.5 12.756 2.77852 14.3931 1.63605 15.5355C0.493574 16.6779 1.01869 18.5 2.57143 18.5H17.4286C18.9813 18.5 19.5064 16.6779 18.3639 15.5355Z"></path></svg>
                    Humedad (DHT22)
                </h2>
                <div class="chart-container">
                    <canvas id="dhtHumChart"></canvas>
                </div>
            </div>
            
            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M18 10C18 6.68629 15.3137 4 12 4C8.68629 4 6 6.68629 6 10H4V10.2C4 12.8407 5.7643 15.1159 8.30799 15.7941L8.42371 19.3411C8.45508 20.3235 9.26129 21.0933 10.25 21.0933H13.75C14.7387 21.0933 15.5449 20.3235 15.5763 19.3411L15.692 15.7941C18.2357 15.1159 20 12.8407 20 10.2V10H18ZM8 10C8 7.79086 9.79086 6 12 6C14.2091 6 16 7.79086 16 10H8Z"></path></svg>
                    Calidad de Aire (MQ135)
                </h2>
                <div class="chart-container">
                    <canvas id="mq135Chart"></canvas>
                </div>
            </div>
            
            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M12 2C13.1046 2 14 2.89543 14 4V5.0708C15.8653 5.44188 17.5581 6.13473 19.0708 7.0708C19.4613 7.31016 19.6074 7.8226 19.368 8.21313C18.6679 9.35607 18 10.6359 18 12C18 13.3641 18.6679 14.6439 19.368 15.7869C19.6074 16.1774 19.4613 16.6898 19.0708 16.9292C17.5581 17.8653 15.8653 18.5581 14 18.9292V20C14 21.1046 13.1046 22 12 22C10.8954 22 10 21.1046 10 20V18.9292C8.13473 18.5581 6.44188 17.8653 4.9292 16.9292C4.53867 16.6898 4.3926 16.1774 4.63203 15.7869C5.33208 14.6439 6 13.3641 6 12C6 10.6359 5.33208 9.35607 4.63203 8.21313C4.3926 7.8226 4.53867 7.31016 4.9292 7.0708C6.44188 6.13473 8.13473 5.44188 10 5.0708V4C10 2.89543 10.8954 2 12 2ZM12 8C9.79086 8 8 9.79086 8 12C8 14.2091 9.79086 16 12 16C14.2091 16 16 14.2091 16 12C16 9.79086 14.2091 8 12 8Z"></path></svg>
                    Intensidad UV (GUVA)
                </h2>
                <div class="chart-container">
                    <canvas id="guvaChart"></canvas>
                </div>
            </div>

            <div class="card">
                <h2 class="card-title">
                    <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor"><path d="M13 10H11V4H13V10ZM13 12H11V14H13V12ZM13 16H11V18H13V16ZM16.7321 16.7321C16.9273 16.5368 17.244 16.5368 17.4392 16.7321C17.6345 16.9273 17.6345 17.244 17.4392 17.4392C16.6341 18.2444 15.691 18.899 14.6568 19.3622C14.3315 19.5186 13.9621 19.3404 13.8057 19.0151C13.6493 18.6898 13.8275 18.3204 14.1528 18.164C15.013 17.7808 15.8016 17.2555 16.4893 16.5678L16.7321 16.7321ZM6.56076 17.4392C6.3655 17.244 6.3655 16.9273 6.56076 16.7321L6.79989 16.5678C7.48766 17.2555 8.27622 17.7808 9.13642 18.164C9.4617 18.3204 9.63989 18.6898 9.4835 19.0151C9.32712 19.3404 8.95772 19.5186 8.63244 19.3622C7.59821 18.899 6.6551 18.2444 5.84998 17.4392L6.56076 17.4392ZM18.164 9.13642C18.3204 9.4617 18.6898 9.63989 19.0151 9.4835C19.3404 9.32712 19.5186 8.95772 19.3622 8.63244C18.899 7.59821 18.2444 6.6551 17.4392 5.84998C17.244 5.65472 16.9273 5.65472 16.7321 5.84998C16.5368 6.04524 16.5368 6.36192 16.7321 6.55718L16.4893 6.79989C17.2555 7.48766 17.7808 8.27622 18.164 9.13642ZM4.63782 9.4835C4.79421 9.15822 4.61602 8.78882 4.29074 8.63244C3.25651 8.16922 2.3134 7.5146 1.50828 6.70948C1.31302 6.51422 0.996332 6.51422 0.80107 6.70948C0.605808 6.90474 0.605808 7.22143 0.80107 7.41669C1.60619 8.22181 2.54929 8.87642 3.58352 9.33964C3.9088 9.49603 4.2782 9.31784 4.43459 8.99256L4.63782 9.4835ZM21.9999 12C21.9999 17.5228 17.5228 22 11.9999 22C6.47708 22 1.99994 17.5228 1.99994 12C1.99994 6.47715 6.47708 2 11.9999 2C17.5228 2 21.9999 6.47715 21.9999 12Z"></path></svg>
                    Latencia de Buses (µs)
                </h2>
                <div class="chart-container">
                    <canvas id="latencyChart"></canvas>
                </div>
            </div>

        </div> </div> <div id="wifiModal" class="modal" style="display:none;position:fixed;z-index:1000;left:0;top:0;width:100%;height:100%;background-color:rgba(0,0,0,0.7);overflow-y:auto;">
    <div class="modal-content" style="background-color:var(--color-card-bg);backdrop-filter:blur(10px);margin:5% auto;padding:24px;border-radius:12px;width:90%;max-width:500px;color:var(--color-text);max-height:85vh;overflow-y:auto;position:relative;">
        <button id="closeModalX" style="position:absolute;top:12px;right:12px;background:var(--color-red);color:white;width:28px;height:28px;border-radius:50%;border:none;font-weight:bold;font-size:16px;">×</button>
        
        <h3 style="margin-top:0;margin-bottom:20px;">Conectar a una red WiFi</h3>
        <button id="scanBtn" class="pause-btn" style="background-color:#10b981;width:100%;margin-bottom:20px;">🔍 Escanear redes</button>
        <div id="networkList" style="margin:16px 0;"></div>
    </div>
</div>

    <script>
       let ws;
    let charts = {};
    let stats = { packets: 0, validReadings: 0, dhtErrors: 0 };
    const MAX_POINTS = 0; // 0 = sin límite
    const MAX_RUNTIME_SEC = 300;
    let isPaused = false; 
    let pausePending = false;
    let currentStatus = "ACTIVE";

    // --- Chart.js config ---
    /* NOTA: Debes asegurarte de estar cargando la librería Chart.js
      ya sea desde internet (si el ESP32 tiene acceso) o incluyéndola 
      localmente si el ESP32 la sirve.
      
      Este código asume que Chart.js ya está cargado.
      Si no lo está, deberás añadir:
      <script src="https://cdn.jsdelivr.net/npm/chart.js"><\/script>
      (Con el carácter de escape '\' antes del /)
      en la sección <head>
    */
    Chart.defaults.color = 'var(--color-text-muted)';
    Chart.defaults.borderColor = 'var(--color-border)';
    Chart.defaults.plugins.legend.display = false;
    Chart.defaults.responsive = true;
    Chart.defaults.maintainAspectRatio = false;
    Chart.defaults.animation = false;


        // Funciones globales para el modal WiFi
        window.togglePasswordForm = function(index) {
            const form = document.getElementById(`passwordForm_${index}`);
            if (!form) {
                console.error('Formulario no encontrado:', `passwordForm_${index}`);
                return;
            }
            if (form.style.display === 'block' || form.style.display === '') {
                form.style.display = 'none';
            } else {
                form.style.display = 'block';
                const passInput = document.getElementById(`wifiPass_${index}`);
                if (passInput) {
                    passInput.focus();
                }
            }
        };

        window.connectToNetwork = function(ssid, index) {
            const passInput = document.getElementById(`wifiPass_${index}`);
            const pass = passInput ? passInput.value : '';
            
            if (!ssid || ssid.trim() === '') {
                alert('Error: SSID vacío');
                return;
            }
            
            const scanBtn = document.getElementById('scanBtn');
            if (scanBtn) {
                scanBtn.disabled = true;
                scanBtn.textContent = 'Conectando...';
            }
            
            fetch('/connect', {
                method: 'POST',
                headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                body: 'ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(pass)
            })
            .then(res => {
                if (!res.ok) {
                    throw new Error(`HTTP ${res.status}: ${res.statusText}`);
                }
                return res.text();
            })
            .then(msg => {
                alert(msg);
                if (msg.includes('Credenciales guardadas') || msg.includes('guardadas')) {
                    document.getElementById('wifiModal').style.display = 'none';
                    // Mostrar mensaje de que se está reconectando
                    const statusEl = document.getElementById('status');
                    if (statusEl) {
                        statusEl.textContent = 'Reconectando...';
                        statusEl.className = 'status-disconnected';
                    }
                }
            })
            .catch(err => {
                console.error('Error al conectar:', err);
                alert('Error de conexión: ' + err.message);
            })
            .finally(() => {
                if (scanBtn) {
                    scanBtn.disabled = false;
                    scanBtn.textContent = '🔍 Escanear redes';
                }
            });
        };

    function togglePause() {
        if (!ws || ws.readyState !== WebSocket.OPEN) {
            console.warn('WebSocket no conectado, no se puede pausar/reanudar');
            return;
        }
        if (pausePending) {
            console.warn('Comando de pausa en curso, espera confirmación');
            return;
        }
        
        const command = isPaused ? "resume" : "pause";
        console.log('Enviando comando:', command);
        pausePending = true;

        const btn = document.getElementById('pauseButton');
        if (btn) {
            btn.disabled = true;
            btn.classList.add('waiting');
        }

        ws.send(JSON.stringify({ cmd: command }));
        // El estado se actualizará cuando recibamos la confirmación del servidor
    }

        /**
         * Función para crear un gráfico
         */
        function createChart(id, type, datasets) {
            const canvas = document.getElementById(id);
            if (!canvas) {
                console.error('Canvas no encontrado:', id);
                return null;
            }
            const ctx = canvas.getContext('2d');
            if (!ctx) {
                console.error('No se pudo obtener contexto 2D para:', id);
                return null;
            }
            
            const chartDatasets = datasets.map((ds, i) => {
                const colors = [
                    { bg: 'rgba(124, 58, 237, 0.2)', border: '#7c3aed' },  // Accent (Purple)
                    { bg: 'rgba(14, 165, 233, 0.2)', border: '#0ea5e9' },  // Sky
                    { bg: 'rgba(16, 185, 129, 0.2)', border: '#10b981' },  // Green
                    { bg: 'rgba(245, 158, 11, 0.2)', border: '#f59e0b' },  // Yellow
                    { bg: 'rgba(249, 115, 22, 0.2)', border: '#f97316' },  // Orange
                    { bg: 'rgba(244, 63, 94, 0.2)', border: '#f43f5e' }    // Red
                ];
                let color = ds.color ? colors.find(c => c.border.includes(ds.color)) || colors[i % colors.length] : colors[i % colors.length];

                return {
                    label: ds.label,
                    data: [],
                    backgroundColor: color.bg,
                    borderColor: color.border,
                    borderWidth: 2,
                    fill: type === 'line',
                    tension: 0.3,
                    pointRadius: 0,
                    pointHitRadius: 10
                };
            });

            return new Chart(ctx, {
                type: type,
                data: { labels: [], datasets: chartDatasets },
                options: {
                    scales: {
                        x: { 
                            ticks: { display: false },
                            grid: { display: false } 
                        },
                        y: { 
                            beginAtZero: true,
                            grid: { color: 'var(--color-border)' },
                            ticks: { color: 'var(--color-text-muted)' }
                        }
                    },
                    plugins: {
                        legend: {
                            display: datasets.length > 1, // Mostrar leyenda si hay más de 1 dataset
                            position: 'bottom',
                            labels: { color: 'var(--color-text-muted)' }
                        }
                    }
                }
            });
        }

        /**
         * Inicializa todos los gráficos
         */
        function initCharts() {
            // Verificar que Chart.js esté cargado
            if (typeof Chart === 'undefined') {
                console.error('Chart.js no está cargado. Esperando...');
                setTimeout(initCharts, 100);
                return;
            }
            
            try {
                charts.ram = createChart('ramChart', 'line', [{ label: 'RAM Libre (KB)', color: 'purple' }]);
                charts.cpu = createChart('cpuChart', 'line', [
                    { label: 'CPU 1 (App)', color: 'sky' }, 
                    { label: 'CPU 0 (Sys)', color: 'green' }
                ]);
                charts.dhtTemp = createChart('dhtTempChart', 'line', [{ label: 'Temp DHT (°C)', color: 'orange' }]);
                charts.dhtHum = createChart('dhtHumChart', 'line', [{ label: 'Hum DHT (%)', color: 'blue' }]);
                charts.mq135 = createChart('mq135Chart', 'bar', [{ label: 'MQ135 (Crudo)', color: 'yellow' }]);
                charts.guva = createChart('guvaChart', 'bar', [{ label: 'GUVA (Crudo)', color: 'purple' }]);
                charts.latency = createChart('latencyChart', 'bar', [
                    { label: 'Latencia DHT (µs)', color: 'red' },
                    { label: 'Latencia ADC (µs)', color: 'yellow' }
                ]);
                console.log('Gráficos inicializados correctamente');
            } catch (error) {
                console.error('Error al inicializar gráficos:', error);
            }
        }

        /**
         * Añade datos a un gráfico (y quita los viejos)
         */
        function addDataToChart(chart, label, ...dataPoints) {
            if (!chart) {
                console.warn('Intento de añadir datos a gráfico nulo');
                return;
            }
            if (MAX_POINTS > 0 && chart.data.labels.length >= MAX_POINTS) {
                chart.data.labels.shift();
                chart.data.datasets.forEach(dataset => dataset.data.shift());
            }
            chart.data.labels.push(label);
            dataPoints.forEach((point, index) => {
                if (chart.data.datasets[index]) {
                    chart.data.datasets[index].data.push(point);
                }
            });
        }

        /**
         * Actualiza un elemento de texto del DOM
         */
        function updateStat(id, value, unit = '') {
            const el = document.getElementById(id);
            if (el) {
                el.textContent = `${value}${unit}`;
            }
        }

        /**
         * Conecta al WebSocket
         */
        function connectWebSocket() {
            const statusEl = document.getElementById('status');
            ws = new WebSocket(`ws://${window.location.hostname}/ws`);

            ws.onopen = () => {
                statusEl.textContent = '✓ Conectado';
                statusEl.className = 'status-connected';
                console.log('WebSocket conectado');
                pausePending = false;
                const btn = document.getElementById('pauseButton');
                if (btn) {
                    btn.disabled = false;
                    btn.classList.remove('waiting');
                }
            };

            ws.onclose = () => {
                statusEl.textContent = '✗ Desconectado';
                statusEl.className = 'status-disconnected';
                pausePending = false;
                const btn = document.getElementById('pauseButton');
                if (btn) {
                    btn.disabled = true;
                    btn.classList.add('waiting');
                }
                setTimeout(connectWebSocket, 3000); // Reconectar cada 3 seg
            };

            ws.onmessage = (event) => {
                // Primero, verificar si es un mensaje de estado
                try {
                    const statusMsg = JSON.parse(event.data);
                    if(statusMsg.status) {
                        console.log("Estado recibido del servidor:", statusMsg.status);
                        // El servidor envía 'paused' o 'running'
                        const serverStatus = statusMsg.status.toLowerCase();
                        currentStatus = statusMsg.status.toUpperCase(); 
                        
                        // Actualizar el estado local basado en la respuesta del servidor
                        updatePauseButton(serverStatus === "paused");
                        updateStat('activeStatus', currentStatus);
                        return; // No es un mensaje de datos, salir
                    }
                    // CORRECCIÓN: Manejar el JSON de escaneo de WiFi
                    if(statusMsg.networks) {
                        console.log("Redes WiFi recibidas:", statusMsg.networks);
                        // Esta lógica se movió al modal, pero la dejamos
                        // por si la usas desde el WS
                        return;
                    }

                } catch(e) {
                    // No es un JSON de estado, probablemente es el buffer de datos
                }

                // Si está pausado, ignorar el buffer de datos (pero no los mensajes de estado)
                if (isPaused) {
                    console.log('Medición pausada, ignorando datos del buffer');
                    return;
                }

                // El resto de tu lógica para procesar el buffer es correcta...
                let buffer;
                try {
                    buffer = JSON.parse(event.data);
                } catch (parseError) {
                    console.error('Error al parsear JSON:', parseError, 'Datos:', event.data);
                    return;
                }
                
                if (Array.isArray(buffer)) {
                    if (buffer.length === 0) {
                        console.warn('Buffer vacío');
                        return;
                    }
                } else if (typeof buffer === 'object' && buffer !== null) {
                    buffer = [buffer];
                } else {
                    console.warn('Mensaje no reconocido:', buffer);
                    return;
                }
                
                stats.packets++;
                
                let lastData = null; // Guardar la última lectura para los stats

                buffer.forEach(data => {
                    // Usar tiempo relativo en segundos desde el inicio
                    const timeSource = (typeof data.uptime === 'number') ? data.uptime : data.ts;
                    const timeSec = Math.floor(timeSource / 1000);
                    const time = timeSec + 's';
                    
                    // CORRECCIÓN DEL BUG (-999):
                    const temp = data.dht_t !== -999 ? data.dht_t : null;
                    const hum = data.dht_h !== -999 ? data.dht_h : null;

                    // Añadir datos a gráficos
                    addDataToChart(charts.ram, time, data.ram_free / 1024);
                    // CORRECCIÓN: Asegurarse que cpu_usage_0 existe
                    addDataToChart(charts.cpu, time, data.cpu_usage, data.cpu_usage_0 || null); 
                    addDataToChart(charts.dhtTemp, time, temp);
                    addDataToChart(charts.dhtHum, time, hum);
                    addDataToChart(charts.mq135, time, data.mq135);
                    addDataToChart(charts.guva, time, data.guva);
                    addDataToChart(charts.latency, time, data.lat_dht, data.lat_adc);
                    
                    if (data.valid) stats.validReadings++;
                    if (data.retries > 0) stats.dhtErrors++;
                    
                    lastData = data;
                });
                
                // Actualizar gráficos con throttling (solo cada 100ms para mejor rendimiento)
                const now = Date.now();
                if (!window.lastChartUpdate || now - window.lastChartUpdate >= 100) {
                    window.lastChartUpdate = now;
                    Object.values(charts).forEach(chart => {
                        if(chart) chart.update('none');
                    });
                }

                // Actualizar los stats de texto con la ÚLTIMA lectura
                if(lastData) {
                    const heapVal = Number.isFinite(lastData.ram_free) ? (lastData.ram_free / 1024).toFixed(1) : '--';
                    const rssiVal = Number.isFinite(lastData.rssi) ? lastData.rssi : '--';
                    const cpu1Val = Number.isFinite(lastData.cpu_usage) ? lastData.cpu_usage.toFixed(1) : '--';
                    const cpu0Val = Number.isFinite(lastData.cpu_usage_0) ? lastData.cpu_usage_0.toFixed(1) : '--';
                    const cpuTempVal = Number.isFinite(lastData.cpu_temp) && lastData.cpu_temp > -200 ? lastData.cpu_temp.toFixed(1) : 'Sin dato';

                    const dhtTempVal = (typeof lastData.dht_t === 'number' && lastData.dht_t !== -999)
                        ? lastData.dht_t.toFixed(1)
                        : 'Error';
                    const dhtHumVal = (typeof lastData.dht_h === 'number' && lastData.dht_h !== -999)
                        ? lastData.dht_h.toFixed(1)
                        : 'Error';

                    const mq135Val = Number.isFinite(lastData.mq135) ? lastData.mq135.toFixed(0) : '--';
                    const guvaVal = Number.isFinite(lastData.guva) ? lastData.guva.toFixed(0) : '--';
                    const uptimeSource = (typeof lastData.uptime === 'number') ? lastData.uptime : lastData.ts;
                    const uptimeSecsRaw = Math.floor(uptimeSource / 1000);
                    const uptimeSecs = Math.min(uptimeSecsRaw, MAX_RUNTIME_SEC);

                    updateStat('ramFree', heapVal, heapVal !== '--' ? ' KB' : '');
                    updateStat('rssi', rssiVal, rssiVal !== '--' ? ' dBm' : '');
                    updateStat('cpuUsage', cpu1Val, cpu1Val !== '--' ? ' %' : '');
                    updateStat('cpuUsage0', cpu0Val, cpu0Val !== '--' ? ' %' : '');
                    updateStat('cpuTemp', cpuTempVal, cpuTempVal !== 'Sin dato' ? ' °C' : '');
                    updateStat('dhtTemp', dhtTempVal, dhtTempVal !== 'Error' ? ' °C' : '');
                    updateStat('dhtHum', dhtHumVal, dhtHumVal !== 'Error' ? ' %' : '');
                    updateStat('mq135', mq135Val);
                    updateStat('guva', guvaVal);
                    updateStat('uptime', uptimeSecs, ' s');
                    updateStat('dhtErrors', stats.dhtErrors);
                }
            };

            ws.onerror = (error) => {
                console.error('WebSocket error:', error);
                pausePending = false;
                const btn = document.getElementById('pauseButton');
                if (btn) {
                    btn.disabled = false;
                    btn.classList.remove('waiting');
                }
            };
        }

        /**
         * Actualiza el botón de pausa
         */
        function updatePauseButton(paused) {
            isPaused = paused;
            pausePending = false;
            const btn = document.getElementById('pauseButton');
            if (btn) {
                btn.disabled = false;
                btn.classList.remove('waiting');
                if (isPaused) {
                    btn.textContent = '▶ Reanudar';
                    btn.classList.add('paused');
                } else {
                    btn.textContent = '⏸ Pausar';
                    btn.classList.remove('paused');
                }
            }
        }

        /**
         * Función que escanea las redes WiFi disponibles (Modal)
         */
        function scanNetworksModal() {
            const list = document.getElementById('networkList');
            const scanBtn = document.getElementById('scanBtn');
            
            if (!list) {
                console.error('Elemento networkList no encontrado');
                return;
            }
            
            // Deshabilitar botón mientras escanea
            if (scanBtn) {
                scanBtn.disabled = true;
                scanBtn.textContent = '⏳ Escaneando...';
            }
            
            // Mostrar mensaje de carga
            list.innerHTML = '<div class="loading" style="text-align:center; padding: 20px; color: var(--color-text-muted);">⏳ Escaneando redes WiFi... Esto puede tardar unos segundos.</div>';
            
            // Hacer petición al servidor ESP32 con timeout
            const controller = new AbortController();
            const timeoutId = setTimeout(() => controller.abort(), 30000); // 30 segundos timeout
            
            fetch('/scan', { signal: controller.signal })
                .then(res => {
                    clearTimeout(timeoutId);
                    if (!res.ok) {
                        throw new Error(`HTTP ${res.status}: ${res.statusText}`);
                    }
                    return res.json();
                })
                .then(networks => {
                    // Si no hay redes
                    if (!networks || networks.length === 0) {
                        list.innerHTML = '<p style="text-align:center;color:var(--color-yellow);padding:20px;">⚠️ No se encontraron redes. Intenta escanear de nuevo.</p>';
                        if (scanBtn) {
                            scanBtn.disabled = false;
                            scanBtn.textContent = '🔍 Escanear redes';
                        }
                        return;
                    }
                    
                    // Construir HTML con las redes encontradas
                    let html = '<h4 style="color:var(--color-text);margin-bottom:16px;">Redes disponibles (' + networks.length + '):</h4>';
                    networks.forEach((net, index) => {
                        // Escapar correctamente el SSID para HTML y JavaScript
                        const ssidEscaped = String(net.ssid || '').replace(/\\/g, '\\\\').replace(/'/g, "\\'").replace(/"/g, "&quot;");
                        const ssidDisplay = String(net.ssid || 'Red sin nombre').replace(/</g, '&lt;').replace(/>/g, '&gt;');
                        
                        // Iconos de señal según RSSI
                        let strengthIcon = '📶';
                        let strengthText = 'Débil';
                        if (net.rssi > -50) {
                            strengthIcon = '📶';
                            strengthText = 'Excelente';
                        } else if (net.rssi > -60) {
                            strengthIcon = '📶';
                            strengthText = 'Buena';
                        } else if (net.rssi > -70) {
                            strengthIcon = '📶';
                            strengthText = 'Regular';
                        }
                        
                        const securityIcon = net.open ? '🔓' : '🔒';
                        const isOpen = net.open === true || net.open === 'true';
                        
                        html += `
                            <div class="network-item" style="padding:16px;background:var(--color-accent-dim);border-radius:12px;margin:12px 0;position:relative;border:1px solid var(--color-card-border);">
                                <div style="display:flex;justify-content:space-between;align-items:center;">
                                    <div style="flex:1;">
                                        <strong style="color:var(--color-text);">${strengthIcon} ${ssidDisplay}</strong> 
                                        <small style="color:var(--color-text-muted);display:block;margin-top:4px;">
                                            ${net.rssi} dBm • ${strengthText} • ${securityIcon} ${isOpen ? 'Abierta' : 'Cifrada'}
                                        </small>
                                    </div>
                                    <button onclick="window.togglePasswordForm(${index})" class="pause-btn" style="width:auto;padding:6px 12px;font-size:12px;background:var(--color-accent);margin-left:12px;">
                                        ${isOpen ? 'Conectar' : 'Seleccionar'}
                                    </button>
                                </div>
                                <div id="passwordForm_${index}" style="display:${isOpen ? 'block' : 'none'};margin-top:16px;padding-top:16px;border-top:1px solid var(--color-card-border);">
                                    <input type="password" id="wifiPass_${index}" placeholder="${isOpen ? 'No requiere contraseña' : 'Ingresa la contraseña'}" style="width:100%;padding:12px;margin:8px 0;background:var(--color-bg);border:1px solid var(--color-card-border);color:var(--color-text);border-radius:8px;" ${isOpen ? 'disabled' : 'required'}>
                                    <button onclick="window.connectToNetwork('${ssidEscaped}', ${index})" class="pause-btn" style="width:100%;background:#10b981;">Conectar</button>
                                </div>
                            </div>
                        `;
                    });
                    
                    list.innerHTML = html;
                    
                    if (scanBtn) {
                        scanBtn.disabled = false;
                        scanBtn.textContent = '🔍 Escanear redes';
                    }
                })
                .catch(err => {
                    clearTimeout(timeoutId);
                    console.error('Error al escanear redes:', err);
                    let errorMsg = '❌ Error al escanear redes WiFi';
                    if (err.name === 'AbortError') {
                        errorMsg = '⏱️ Tiempo de espera agotado. Intenta de nuevo.';
                    } else if (err.message) {
                        errorMsg += ': ' + err.message;
                    }
                    list.innerHTML = '<p style="text-align:center;color:#f43f5e;padding:20px;">' + errorMsg + '</p>';
                    if (scanBtn) {
                        scanBtn.disabled = false;
                        scanBtn.textContent = '🔍 Escanear redes';
                    }
                });
        }
        
        // --- INICIO DE LA APLICACIÓN ---
        window.onload = () => {
            // Esperar a que Chart.js esté completamente cargado
            if (typeof Chart !== 'undefined') {
                initCharts();
            } else {
                console.warn('Chart.js no está disponible. Los gráficos no funcionarán.');
            }
            connectWebSocket();
            const pauseBtn = document.getElementById('pauseButton');
            if (pauseBtn) {
                pauseBtn.addEventListener('click', togglePause);
            }
            
            // Configuración WiFi Modal
            const wifiModal = document.getElementById('wifiModal');
            const closeModalX = document.getElementById('closeModalX');
            const wifiBtn = document.getElementById('wifiBtn');
            const scanBtn = document.getElementById('scanBtn');

            wifiBtn.onclick = () => {
                wifiModal.style.display = 'block';
                scanNetworksModal(); // Escanear al abrir
            };

            if (closeModalX) {
                closeModalX.onclick = () => {
                    wifiModal.style.display = 'none';
                };
            }

            // Cerrar modal si se hace clic fuera del contenido
            wifiModal.onclick = (e) => {
                if (e.target === wifiModal) {
                    wifiModal.style.display = 'none';
                }
            };

            // Botón de escanear dentro del modal
            scanBtn.onclick = scanNetworksModal;
        };

    </script>
</body>
</html>
)rawliteral";
#endif // WEB_PAGE_H