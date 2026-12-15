(() => {
  'use strict';

  const store = window.SBStore;

  const countersEl = document.getElementById('counters');
  const priorityBody = document.getElementById('priorityBody');
  const regularBody = document.getElementById('regularBody');
  const priorityCount = document.getElementById('priorityCount');
  const regularCount = document.getElementById('regularCount');
  const queueSummary = document.getElementById('queueSummary');
  const activityList = document.getElementById('activityList');
  const searchResult = document.getElementById('searchResult');
  const searchForm = document.getElementById('searchForm');
  const searchInput = document.getElementById('searchInput');
  const issueForm = document.getElementById('issueForm');
  const accountInput = document.getElementById('account');
  const nameInput = document.getElementById('name');
  const serviceSelect = document.getElementById('service');
  const priorityInput = document.getElementById('priority');
  const undoBtn = document.getElementById('undoBtn');
  const resetBtn = document.getElementById('resetBtn');
  const soundBtn = document.getElementById('soundBtn');
  const toastEl = document.getElementById('toast');
  const clockDate = document.getElementById('clockDate');
  const clockTime = document.getElementById('clockTime');
  const statServing = document.getElementById('statServing');
  const statWaiting = document.getElementById('statWaiting');
  const statWaitingSub = document.getElementById('statWaitingSub');
  const statServed = document.getElementById('statServed');
  const statAvg = document.getElementById('statAvg');

  const registerBody = document.getElementById('registerBody');
  const registerFilter = document.getElementById('registerFilter');
  const registerCount = document.getElementById('registerCount');

  const repIssued = document.getElementById('repIssued');
  const repCompleted = document.getElementById('repCompleted');
  const repCompletedSub = document.getElementById('repCompletedSub');
  const repWait = document.getElementById('repWait');
  const repService = document.getElementById('repService');
  const serviceBars = document.getElementById('serviceBars');
  const counterReport = document.getElementById('counterReport');
  const priorityShare = document.getElementById('priorityShare');
  const priorityShareBar = document.getElementById('priorityShareBar');
  const recentBody = document.getElementById('recentBody');
  const recentCount = document.getElementById('recentCount');

  const exportBtn = document.getElementById('exportBtn');
  const printBtn = document.getElementById('printBtn');

  const timeFormatter = new Intl.DateTimeFormat(undefined, {
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit'
  });
  const dateFormatter = new Intl.DateTimeFormat(undefined, {
    weekday: 'short',
    day: '2-digit',
    month: 'short',
    year: 'numeric'
  });

  let toastTimer = null;
  let searchQuery = '';

  /* ------------------------------------------------------------------ */
  /*  demo data                                                         */
  /* ------------------------------------------------------------------ */

  let state = store.loadState();

  /* ------------------------------------------------------------------ */
  /*  utilities                                                         */
  /* ------------------------------------------------------------------ */

  function escapeHtml(value) {
    return String(value).replace(/[&<>"']/g, (character) => ({
      '&': '&amp;',
      '<': '&lt;',
      '>': '&gt;',
      '"': '&quot;',
      "'": '&#39;'
    }[character]));
  }

  function tokenLabel(number) {
    return 'T-' + String(number).padStart(3, '0');
  }

  function formatDuration(milliseconds) {
    const total = Math.max(0, Math.floor(milliseconds / 1000));
    const hours = Math.floor(total / 3600);
    const minutes = Math.floor((total % 3600) / 60);
    const seconds = total % 60;

    if (hours > 0) {
      return hours + ':' + String(minutes).padStart(2, '0') + ':' +
        String(seconds).padStart(2, '0');
    }
    if (minutes > 0) {
      return String(minutes).padStart(2, '0') + ':' +
        String(seconds).padStart(2, '0');
    }
    return seconds + 's';
  }

  function formatClock(timestamp) {
    return timeFormatter.format(new Date(timestamp));
  }

  function statusLabel(status) {
    if (status === 'serving') return 'Serving';
    if (status === 'served') return 'Served';
    return 'Waiting';
  }

  function getCounter(counterId) {
    return state.counters.find((counter) => counter.id === counterId) || null;
  }

  function tokenById(tokenId) {
    return state.tokens.find((token) => token.id === tokenId) || null;
  }

  function waitingTokens() {
    return state.tokens
      .filter((token) => token.status === 'waiting')
      .sort((a, b) => {
        const priorityDifference = Number(b.priority) - Number(a.priority);
        return priorityDifference !== 0 ? priorityDifference : a.issuedAt - b.issuedAt;
      });
  }

  function average(values) {
    if (!values.length) {
      return 0;
    }
    return values.reduce((sum, value) => sum + value, 0) / values.length;
  }

  function persist() {
    store.save(state);
  }

  function toast(message, kind) {
    toastEl.textContent = message;
    toastEl.className = 'toast show' + (kind === 'error' ? ' error' : '');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => {
      toastEl.className = 'toast';
    }, 3200);
  }

  function pushAction(action) {
    state.actions.push({
      type: action.type,
      tokenId: action.tokenId,
      counterId: action.counterId == null ? null : action.counterId,
      at: Date.now()
    });
    if (state.actions.length > 60) {
      state.actions.shift();
    }
  }

  function addActivity(kind, text) {
    state.activity.unshift({ at: Date.now(), kind, text });
    if (state.activity.length > 40) {
      state.activity.pop();
    }
  }

  /* ------------------------------------------------------------------ */
  /*  actions                                                           */
  /* ------------------------------------------------------------------ */

  function issueToken(account, name, service, priority) {
    const token = {
      id: 't' + Date.now().toString(36) + Math.random().toString(36).slice(2, 7),
      number: state.nextNumber++,
      name,
      account,
      service,
      priority: Boolean(priority),
      status: 'waiting',
      issuedAt: Date.now(),
      calledAt: null,
      servedAt: null,
      counterId: null
    };

    state.tokens.push(token);
    pushAction({ type: 'issue', tokenId: token.id, counterId: null });
    addActivity('issue', tokenLabel(token.number) + ' issued · ' + token.service);
    return token;
  }

  function callNext(counterId) {
    const counter = getCounter(counterId);
    if (!counter) {
      return;
    }
    if (counter.currentId) {
      toast('Counter ' + counterId + ' is already serving a token.', 'error');
      return;
    }

    const next = waitingTokens()[0];
    if (!next) {
      toast('No tokens are waiting in the queue.', 'error');
      return;
    }

    next.status = 'serving';
    next.calledAt = Date.now();
    next.counterId = counterId;
    counter.currentId = next.id;

    pushAction({ type: 'call', tokenId: next.id, counterId });
    addActivity('call', tokenLabel(next.number) + ' called to counter ' + counterId);
    toast(tokenLabel(next.number) + ' is now serving at counter ' + counterId + '.', 'success');
    if (window.SBSound) {
      window.SBSound.announceCall(next.number, counterId);
    }
    render();
  }

  function completeService(counterId) {
    const counter = getCounter(counterId);
    if (!counter || !counter.currentId) {
      toast('Counter ' + counterId + ' is not serving anyone.', 'error');
      return;
    }

    const token = tokenById(counter.currentId);
    if (!token) {
      counter.currentId = null;
      render();
      return;
    }

    token.status = 'served';
    token.servedAt = Date.now();
    counter.currentId = null;

    pushAction({ type: 'complete', tokenId: token.id, counterId });
    addActivity('complete', tokenLabel(token.number) + ' completed at counter ' + counterId);
    toast(tokenLabel(token.number) + ' completed. Counter ' + counterId + ' is free.', 'success');
    render();
  }

  function undo() {
    const action = state.actions.pop();
    if (!action) {
      toast('There is nothing to undo.', 'error');
      return;
    }

    const token = tokenById(action.tokenId);
    if (!token) {
      toast('That token no longer exists, so it cannot be undone.', 'error');
      return;
    }

    if (action.type === 'issue') {
      if (token.status !== 'waiting') {
        state.actions.push(action);
        toast('Only a waiting token can be removed by undo.', 'error');
        return;
      }
      state.tokens = state.tokens.filter((item) => item.id !== token.id);
      if (token.number === state.nextNumber - 1) {
        state.nextNumber--;
      }
      addActivity('undo', 'Removed ' + tokenLabel(token.number) + ' from the queue');
      toast(tokenLabel(token.number) + ' removed from the queue.', 'success');
      render();
      return;
    }

    if (action.type === 'call') {
      const counter = getCounter(action.counterId);
      if (!counter || counter.currentId !== token.id || token.status !== 'serving') {
        state.actions.push(action);
        toast('That call cannot be undone because the counter state changed.', 'error');
        return;
      }
      token.status = 'waiting';
      token.calledAt = null;
      token.counterId = null;
      counter.currentId = null;
      addActivity('undo', 'Returned ' + tokenLabel(token.number) + ' to the queue');
      toast(tokenLabel(token.number) + ' is waiting again.', 'success');
      render();
      return;
    }

    if (action.type === 'complete') {
      const counter = getCounter(action.counterId);
      if (!counter || counter.currentId || token.status !== 'served') {
        state.actions.push(action);
        toast('That completion cannot be undone right now.', 'error');
        return;
      }
      token.status = 'serving';
      token.servedAt = null;
      counter.currentId = token.id;
      addActivity('undo', 'Reopened ' + tokenLabel(token.number) + ' at counter ' + counter.id);
      toast(tokenLabel(token.number) + ' is serving again at counter ' + counter.id + '.', 'success');
      render();
    }
  }

  /* ------------------------------------------------------------------ */
  /*  rendering: live desk                                              */
  /* ------------------------------------------------------------------ */

  function renderStats() {
    const waiting = state.tokens.filter((token) => token.status === 'waiting');
    const serving = state.tokens.filter((token) => token.status === 'serving');
    const served = state.tokens.filter((token) => token.status === 'served');
    const priorityWaiting = waiting.filter((token) => token.priority).length;
    const regularWaiting = waiting.length - priorityWaiting;

    statServing.textContent = String(serving.length);
    statWaiting.textContent = String(waiting.length);
    statServed.textContent = String(served.length);
    statWaitingSub.textContent = 'priority ' + priorityWaiting + ' · regular ' + regularWaiting;

    const measured = served.filter((token) => token.calledAt);
    const averageWait = average(measured.map((token) => token.calledAt - token.issuedAt));
    statAvg.textContent = measured.length ? formatDuration(averageWait) : '--';
  }

  function renderCounters() {
    const hasWaiting = state.tokens.some((token) => token.status === 'waiting');

    countersEl.innerHTML = state.counters.map((counter) => {
      const token = tokenById(counter.currentId);

      if (token) {
        return '' +
          '<article class="counter-card busy">' +
            '<div class="counter-head">' +
              '<span class="counter-name">Counter ' + counter.id + '</span>' +
              '<span class="status-dot on"></span>' +
              '<span class="status-text">Serving</span>' +
            '</div>' +
            '<div class="serving-token">' + tokenLabel(token.number) + '</div>' +
            '<div class="serving-name">' + escapeHtml(token.name) + '</div>' +
            '<div class="serving-service">' + escapeHtml(token.service) + '</div>' +
            '<div class="serving-meta">Elapsed <span class="live" data-since="' +
              token.calledAt + '">' + formatDuration(Date.now() - token.calledAt) +
            '</span></div>' +
            '<button class="btn primary block" type="button" data-action="complete" data-counter="' +
              counter.id + '">Complete service</button>' +
          '</article>';
      }

      return '' +
        '<article class="counter-card idle">' +
          '<div class="counter-head">' +
            '<span class="counter-name">Counter ' + counter.id + '</span>' +
            '<span class="status-dot"></span>' +
            '<span class="status-text">Idle</span>' +
          '</div>' +
          '<div class="idle-art">' +
            '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">' +
              '<circle cx="12" cy="8" r="3.2"></circle>' +
              '<path d="M5.5 20c.8-3.2 3.4-5 6.5-5s5.7 1.8 6.5 5"></path>' +
            '</svg>' +
          '</div>' +
          '<p class="idle-text">No customer at this counter</p>' +
          '<button class="btn primary block" type="button" data-action="call" data-counter="' +
            counter.id + '"' + (hasWaiting ? '' : ' disabled') + '>Call next token</button>' +
        '</article>';
    }).join('');
  }

  function queueRows(tokens) {
    if (!tokens.length) {
      return '<tr><td class="empty-row" colspan="5">No tokens waiting in this lane.</td></tr>';
    }

    return tokens.map((token, index) => {
      return '' +
        '<tr>' +
          '<td class="muted">' + (index + 1) + '</td>' +
          '<td><span class="token-cell">' + tokenLabel(token.number) + '</span></td>' +
          '<td>' + escapeHtml(token.name) +
            '<span class="account">' + escapeHtml(token.account) + '</span></td>' +
          '<td>' + escapeHtml(token.service) + '</td>' +
          '<td><span class="live" data-since="' + token.issuedAt + '">' +
            formatDuration(Date.now() - token.issuedAt) + '</span></td>' +
        '</tr>';
    }).join('');
  }

  function renderQueues() {
    const waiting = state.tokens.filter((token) => token.status === 'waiting');
    const priority = waiting
      .filter((token) => token.priority)
      .sort((a, b) => a.issuedAt - b.issuedAt);
    const regular = waiting
      .filter((token) => !token.priority)
      .sort((a, b) => a.issuedAt - b.issuedAt);

    priorityCount.textContent = priority.length + ' waiting';
    regularCount.textContent = regular.length + ' waiting';
    if (queueSummary) {
      queueSummary.textContent = waiting.length + ' waiting';
    }
    priorityBody.innerHTML = queueRows(priority);
    regularBody.innerHTML = queueRows(regular);
  }

  function renderActivity() {
    if (!state.activity.length) {
      activityList.innerHTML = '<li><span class="event-text">No activity yet.</span></li>';
      return;
    }

    activityList.innerHTML = state.activity.slice(0, 12).map((item) => {
      return '' +
        '<li>' +
          '<span class="dot ' + escapeHtml(item.kind) + '"></span>' +
          '<span class="event-text">' + escapeHtml(item.text) + '</span>' +
          '<time>' + formatClock(item.at) + '</time>' +
        '</li>';
    }).join('');
  }

  function renderSearch() {
    if (!searchQuery) {
      searchResult.innerHTML =
        '<p class="empty">Search by token number, account or customer name.</p>';
      return;
    }

    const lower = searchQuery.toLowerCase();
    const numeric = lower.replace(/^t-?/, '');
    const wantedNumber = /^\d+$/.test(numeric) ? Number(numeric) : null;

    const matches = state.tokens
      .filter((token) => {
        if (wantedNumber !== null && token.number === wantedNumber) {
          return true;
        }
        return token.account.toLowerCase().includes(lower) ||
          token.name.toLowerCase().includes(lower);
      })
      .sort((a, b) => b.number - a.number)
      .slice(0, 6);

    if (!matches.length) {
      searchResult.innerHTML =
        '<p class="empty">No token found for “' + escapeHtml(searchQuery) + '”.</p>';
      return;
    }

    searchResult.innerHTML = matches.map((token) => {
      const counterText = token.counterId ? ' · Counter ' + token.counterId : '';
      return '' +
        '<div class="search-hit">' +
          '<div class="search-hit-top">' +
            '<span class="token-cell">' + tokenLabel(token.number) + '</span>' +
            '<span class="badge ' + token.status + '">' + statusLabel(token.status) + '</span>' +
          '</div>' +
          '<div class="search-hit-name">' + escapeHtml(token.name) + ' · ' +
            escapeHtml(token.account) + '</div>' +
          '<div class="search-hit-meta">' + escapeHtml(token.service) + counterText +
            ' · Issued ' + formatClock(token.issuedAt) + '</div>' +
        '</div>';
    }).join('');
  }

  /* ------------------------------------------------------------------ */
  /*  rendering: token register                                         */
  /* ------------------------------------------------------------------ */

  function renderRegister() {
    const filter = registerFilter ? registerFilter.value : 'all';
    const tokens = state.tokens
      .filter((token) => filter === 'all' || token.status === filter)
      .sort((a, b) => b.number - a.number);

    if (registerCount) {
      registerCount.textContent = tokens.length + (tokens.length === 1 ? ' token' : ' tokens');
    }

    if (!tokens.length) {
      registerBody.innerHTML =
        '<tr><td class="empty-row" colspan="7">No tokens in this view yet.</td></tr>';
      return;
    }

    registerBody.innerHTML = tokens.map((token) => {
      const latest = token.servedAt || token.calledAt || token.issuedAt;
      return '' +
        '<tr>' +
          '<td><span class="token-cell">' + tokenLabel(token.number) + '</span></td>' +
          '<td>' + escapeHtml(token.name) +
            '<span class="account">' + escapeHtml(token.account) + '</span></td>' +
          '<td>' + escapeHtml(token.service) + '</td>' +
          '<td><span class="badge ' + (token.priority ? 'priority' : 'served') + '">' +
            (token.priority ? 'Priority' : 'Regular') + '</span></td>' +
          '<td><span class="badge ' + token.status + '">' + statusLabel(token.status) +
            '</span></td>' +
          '<td class="muted">' + formatClock(latest) + '</td>' +
          '<td class="muted">' + (token.counterId ? 'C-' + token.counterId : '—') + '</td>' +
        '</tr>';
    }).join('');
  }

  /* ------------------------------------------------------------------ */
  /*  rendering: reports                                                */
  /* ------------------------------------------------------------------ */

  function renderReports() {
    const served = state.tokens.filter((token) => token.status === 'served');
    const priorityServed = served.filter((token) => token.priority);
    const regularServed = served.length - priorityServed.length;

    repIssued.textContent = String(state.tokens.length);
    repCompleted.textContent = String(served.length);
    repCompletedSub.textContent = 'priority ' + priorityServed.length + ' · regular ' + regularServed;

    const waits = served
      .filter((token) => token.calledAt)
      .map((token) => token.calledAt - token.issuedAt);
    repWait.textContent = waits.length ? formatDuration(average(waits)) : '--';

    const durations = served
      .filter((token) => token.calledAt && token.servedAt)
      .map((token) => token.servedAt - token.calledAt);
    repService.textContent = durations.length ? formatDuration(average(durations)) : '--';

    /* service breakdown */
    const counts = new Map();
    served.forEach((token) => {
      counts.set(token.service, (counts.get(token.service) || 0) + 1);
    });
    const breakdown = Array.from(counts.entries())
      .sort((a, b) => b[1] - a[1]);
    const maxCount = breakdown.length ? breakdown[0][1] : 0;

    if (!breakdown.length) {
      serviceBars.innerHTML =
        '<p class="empty">Complete a service to see the breakdown.</p>';
    } else {
      serviceBars.innerHTML = breakdown.map(([service, count]) => {
        const width = maxCount ? Math.round((count / maxCount) * 100) : 0;
        return '' +
          '<div class="bar-row">' +
            '<span class="bar-label">' + escapeHtml(service) + '</span>' +
            '<span class="bar-track"><span class="bar-fill" style="width:' + width + '%"></span></span>' +
            '<span class="bar-value">' + count + '</span>' +
          '</div>';
      }).join('');
    }

    /* counter performance */
    counterReport.innerHTML = state.counters.map((counter) => {
      const handled = served.filter((token) => token.counterId === counter.id);
      const times = handled
        .filter((token) => token.calledAt && token.servedAt)
        .map((token) => token.servedAt - token.calledAt);
      return '' +
        '<div class="counter-row">' +
          '<span>Counter ' + counter.id + '</span>' +
          '<strong>' + handled.length + '</strong>' +
          '<span>' + (times.length ? formatDuration(average(times)) : '—') + '</span>' +
        '</div>';
    }).join('');

    /* priority share */
    const share = served.length
      ? Math.round((priorityServed.length / served.length) * 100)
      : 0;
    priorityShare.textContent = share + '%';
    priorityShareBar.style.width = share + '%';

    /* recently completed */
    const recent = served
      .slice()
      .sort((a, b) => b.servedAt - a.servedAt)
      .slice(0, 6);

    recentCount.textContent = served.length + ' completed';

    if (!recent.length) {
      recentBody.innerHTML =
        '<tr><td class="empty-row" colspan="6">No completed services yet.</td></tr>';
    } else {
      recentBody.innerHTML = recent.map((token) => {
        const wait = token.calledAt ? token.calledAt - token.issuedAt : null;
        const duration = token.calledAt && token.servedAt
          ? token.servedAt - token.calledAt
          : null;
        return '' +
          '<tr>' +
            '<td><span class="token-cell">' + tokenLabel(token.number) + '</span></td>' +
            '<td>' + escapeHtml(token.name) + '</td>' +
            '<td>' + escapeHtml(token.service) + '</td>' +
            '<td class="muted">' + (wait == null ? '—' : formatDuration(wait)) + '</td>' +
            '<td class="muted">' + (duration == null ? '—' : formatDuration(duration)) + '</td>' +
            '<td class="muted">' + (token.counterId ? 'C-' + token.counterId : '—') + '</td>' +
          '</tr>';
      }).join('');
    }
  }

  /* ------------------------------------------------------------------ */
  /*  rendering: all                                                    */
  /* ------------------------------------------------------------------ */

  function render() {
    renderStats();
    renderCounters();
    renderQueues();
    renderActivity();
    renderSearch();
    renderRegister();
    renderReports();
    persist();
  }

  function tick() {
    const now = Date.now();
    clockDate.textContent = dateFormatter.format(new Date(now));
    clockTime.textContent = timeFormatter.format(new Date(now));

    document.querySelectorAll('.live[data-since]').forEach((element) => {
      const since = Number(element.dataset.since);
      if (Number.isFinite(since)) {
        element.textContent = formatDuration(now - since);
      }
    });
  }

  /* ------------------------------------------------------------------ */
  /*  export / print                                                    */
  /* ------------------------------------------------------------------ */

  function exportCsv() {
    const rows = [
      ['Token', 'Customer', 'Account', 'Service', 'Lane', 'Status',
        'Counter', 'Issued', 'Called', 'Served']
    ];

    state.tokens
      .slice()
      .sort((a, b) => a.number - b.number)
      .forEach((token) => {
        rows.push([
          tokenLabel(token.number),
          token.name,
          token.account,
          token.service,
          token.priority ? 'Priority' : 'Regular',
          statusLabel(token.status),
          token.counterId ? 'Counter ' + token.counterId : '',
          formatClock(token.issuedAt),
          token.calledAt ? formatClock(token.calledAt) : '',
          token.servedAt ? formatClock(token.servedAt) : ''
        ]);
      });

    const csv = rows.map((row) => {
      return row.map((cell) => {
        const text = String(cell).replace(/"/g, '""');
        return /[",\n]/.test(text) ? '"' + text + '"' : text;
      }).join(',');
    }).join('\r\n');

    const blob = new Blob(['\ufeff' + csv], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = 'smartbank-tokens.csv';
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    URL.revokeObjectURL(url);

    toast('Token register exported as CSV.', 'success');
  }

  /* ------------------------------------------------------------------ */
  /*  events                                                            */
  /* ------------------------------------------------------------------ */

  issueForm.addEventListener('submit', (event) => {
    event.preventDefault();

    const account = accountInput.value.trim().toUpperCase();
    const name = nameInput.value.trim();

    if (!/^[A-Z0-9_-]{3,20}$/.test(account)) {
      toast('Enter a valid account number (3-20 letters, digits, - or _).', 'error');
      accountInput.focus();
      return;
    }
    if (name.length < 2) {
      toast('Enter the customer name.', 'error');
      nameInput.focus();
      return;
    }

    const token = issueToken(account, name, serviceSelect.value, priorityInput.checked);
    issueForm.reset();
    priorityInput.checked = false;
    toast(tokenLabel(token.number) + ' issued for ' + token.name + '.', 'success');
    render();
  });

  accountInput.addEventListener('input', () => {
    const value = accountInput.value.trim().toLowerCase();
    if (!value) {
      return;
    }
    const match = state.tokens.find((token) => token.account.toLowerCase() === value);
    if (match && !nameInput.value.trim()) {
      nameInput.value = match.name;
    }
  });

  searchForm.addEventListener('submit', (event) => {
    event.preventDefault();
    searchQuery = searchInput.value.trim();
    renderSearch();
  });

  searchInput.addEventListener('input', () => {
    if (!searchInput.value.trim()) {
      searchQuery = '';
      renderSearch();
    }
  });

  document.addEventListener('click', (event) => {
    const button = event.target.closest('[data-action]');
    if (!button) {
      return;
    }
    const counterId = Number(button.dataset.counter);
    if (button.dataset.action === 'call') {
      callNext(counterId);
    } else if (button.dataset.action === 'complete') {
      completeService(counterId);
    }
  });

  undoBtn.addEventListener('click', undo);

  resetBtn.addEventListener('click', () => {
    if (!window.confirm('Reset the demo? All tokens and activity will be cleared.')) {
      return;
    }
    state = store.seedState();
    searchQuery = '';
    searchInput.value = '';
    if (registerFilter) {
      registerFilter.value = 'all';
    }
    render();
    toast('Demo reset to sample data.', 'success');
  });

  if (registerFilter) {
    registerFilter.addEventListener('change', renderRegister);
  }

  function renderSoundButton() {
    if (!soundBtn) {
      return;
    }
    const enabled = Boolean(window.SBSound && window.SBSound.enabled);
    soundBtn.textContent = 'Sound: ' + (enabled ? 'On' : 'Off');
    soundBtn.setAttribute('aria-pressed', enabled ? 'true' : 'false');
    soundBtn.classList.toggle('on', enabled);
  }

  if (soundBtn) {
    soundBtn.addEventListener('click', () => {
      if (!window.SBSound) {
        toast('Sound is not supported in this browser.', 'error');
        return;
      }
      const next = !window.SBSound.enabled;
      window.SBSound.setEnabled(next);
      if (next) {
        window.SBSound.unlock();
        window.SBSound.test();
      }
      renderSoundButton();
      toast(
        next
          ? 'Announcement sound is on. Calling a token will chime and speak.'
          : 'Announcement sound is off.',
        'success'
      );
    });
  }

  if (exportBtn) {
    exportBtn.addEventListener('click', exportCsv);
  }

  if (printBtn) {
    printBtn.addEventListener('click', () => window.print());
  }

  /* highlight the nav link for the section in view */
  const navLinks = Array.from(document.querySelectorAll('.nav-link'));
  const sections = navLinks
    .map((link) => document.querySelector(link.getAttribute('href')))
    .filter(Boolean);

  if ('IntersectionObserver' in window && sections.length) {
    const observer = new IntersectionObserver((entries) => {
      entries.forEach((entry) => {
        if (!entry.isIntersecting) {
          return;
        }
        navLinks.forEach((link) => {
          link.classList.toggle(
            'active',
            link.getAttribute('href') === '#' + entry.target.id
          );
        });
      });
    }, { rootMargin: '-45% 0px -50% 0px', threshold: 0 });

    sections.forEach((section) => observer.observe(section));
  }

  renderSoundButton();
  render();
  tick();
  setInterval(tick, 1000);
})();
