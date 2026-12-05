# Obraz Node-RED z dwoma dodatkowymi pakietami: zapis do InfluxDB i dashboard.
# Używa go docker-compose.yml (usługa nodered).
FROM nodered/node-red:5.0.10

# InfluxDB 2.x (węzły influxdb out / influxdb in)
RUN npm install --no-audit --no-fund node-red-contrib-influxdb@0.7.0
# Dashboard 2.0 (tabela, wykresy, formularz)
RUN npm install --no-audit --no-fund @flowfuse/node-red-dashboard@1.38.0
