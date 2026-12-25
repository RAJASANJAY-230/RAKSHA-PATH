async function refreshDashboard() {
  try {
    const [latestRes, logsRes] = await Promise.all([
      fetch('/api/latest'),
      fetch('/api/logs')
    ]);
    const data = await latestRes.json();
    const logs = await logsRes.json();

    if (data.node && data.node.node_id) {
      document.getElementById('nodeInfo').innerText =
        `${data.node.node_id} • ${data.node.location_name}`;
    }

    const latest = data.latest;
    if (latest && latest.status_text) {
      document.getElementById('rainVal').innerText = `${latest.rain_percent}%`;
      const radarEl = document.getElementById('radarVal');
      radarEl.innerText = latest.radar_detected ? 'HUMAN DETECTED' : 'CLEAR';
      radarEl.style.color = latest.radar_detected ? '#f87171' : '#34d399';

      document.getElementById('hazardVal').innerText = `${latest.hazard_score}%`;
      document.getElementById('statusText').innerText = latest.status_text;
      document.getElementById('signalBadge').innerText = `SIGNAL: ${latest.signal_state}`;

      const banner = document.getElementById('statusBanner');
      const levelClasses = ['safe', 'warn', 'danger', 'sos'];
      banner.className = `status-banner ${levelClasses[latest.alert_level] || 'safe'}`;
    }

    if (data.stats) {
      document.getElementById('statsVal').innerText =
        `${data.stats.total_logs || 0} (${data.stats.critical_count || 0} / ${data.stats.sos_count || 0})`;
    }

    const tbody = document.getElementById('logsBody');
    tbody.innerHTML = logs.map(row => `
      <tr>
        <td>#${row.id}</td>
        <td>${row.created_at}</td>
        <td>${row.rain_percent}%</td>
        <td>${row.radar_detected ? 'DETECTED' : 'Clear'}</td>
        <td>${row.hazard_score}%</td>
        <td>${row.signal_state}</td>
        <td>${row.status_text}</td>
      </tr>
    `).join('');
  } catch (err) {
    console.error('Dashboard fetch error:', err);
  }
}

async function sendSim(rainPercent, radarDetected) {
  await fetch('/api/telemetry', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
      node_id: 'NODE-RH-01',
      rain_percent: rainPercent,
      radar_detected: radarDetected
    })
  });
  refreshDashboard();
}

refreshDashboard();
setInterval(refreshDashboard, 1500);