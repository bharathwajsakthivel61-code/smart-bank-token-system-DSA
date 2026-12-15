/* Shared state store for the SmartBank demo.
   Used by both the desk dashboard (app.js) and the TV display (tv.js)
   so the two windows always show the same queue. */

(() => {
  'use strict';

  const KEY = 'smartbank.token.v1';
  const COUNTER_COUNT = 3;
  const MINUTE = 60 * 1000;

  function seedState() {
    const now = Date.now();

    function make(number, name, account, service, priority, status,
                  issuedAgo, calledAgo, servedAgo, counterId) {
      return {
        id: 'seed-' + number,
        number,
        name,
        account,
        service,
        priority,
        status,
        issuedAt: now - issuedAgo * MINUTE,
        calledAt: calledAgo == null ? null : now - calledAgo * MINUTE,
        servedAt: servedAgo == null ? null : now - servedAgo * MINUTE,
        counterId: counterId == null ? null : counterId
      };
    }

    return {
      nextNumber: 13,
      tokens: [
        make(1, 'Aarav Shah', 'SB1004', 'Cash Deposit', true, 'served', 42, 38, 34, 1),
        make(2, 'Meera Iyer', 'SB1005', 'Passbook Update', false, 'served', 40, 35, 33, 2),
        make(3, 'Rohan Das', 'SB1006', 'Cash Withdrawal', false, 'served', 36, 30, 28, 1),
        make(4, 'Kavya Nair', 'SB1007', 'Loan Enquiry', false, 'served', 32, 26, 22, 2),
        make(5, 'Ishaan Verma', 'SB1008', 'Cheque Clearance', false, 'served', 28, 21, 19, 1),
        make(6, 'Anita Rao', 'SB1001', 'Cash Deposit', false, 'serving', 18, 6, null, 1),
        make(7, 'Rahul Mehta', 'SB1002', 'Loan Enquiry', true, 'serving', 15, 3, null, 2),
        make(8, 'Priya Sharma', 'SB1003', 'Account Opening', true, 'waiting', 12),
        make(9, 'Vikram Singh', 'SB1009', 'Cash Withdrawal', false, 'waiting', 10),
        make(10, 'Neha Gupta', 'SB1010', 'Passbook Update', false, 'waiting', 8),
        make(11, 'S. Krishnan', 'SB1011', 'Cash Deposit', true, 'waiting', 6),
        make(12, 'Arjun Patel', 'SB1012', 'Cheque Clearance', false, 'waiting', 4)
      ],
      counters: [
        { id: 1, currentId: 'seed-6' },
        { id: 2, currentId: 'seed-7' },
        { id: 3, currentId: null }
      ],
      activity: [
        { at: now - 3 * MINUTE, kind: 'call', text: 'T-007 called to counter 2' },
        { at: now - 6 * MINUTE, kind: 'call', text: 'T-006 called to counter 1' },
        { at: now - 19 * MINUTE, kind: 'complete', text: 'T-005 completed at counter 1' },
        { at: now - 22 * MINUTE, kind: 'issue', text: 'T-012 issued · Cheque Clearance' }
      ],
      actions: []
    };
  }

  function save(state) {
    try {
      localStorage.setItem(KEY, JSON.stringify(state));
    } catch (error) {
      /* private mode or storage full: the demo still works in memory */
    }
  }

  function loadState() {
    try {
      const raw = localStorage.getItem(KEY);
      if (!raw) {
        const fresh = seedState();
        save(fresh);
        return fresh;
      }
      const saved = JSON.parse(raw);
      if (!saved || !Array.isArray(saved.tokens) ||
          !Array.isArray(saved.counters) ||
          saved.counters.length !== COUNTER_COUNT) {
        const fresh = seedState();
        save(fresh);
        return fresh;
      }
      saved.activity = Array.isArray(saved.activity) ? saved.activity : [];
      saved.actions = Array.isArray(saved.actions) ? saved.actions : [];
      saved.nextNumber = Number.isFinite(saved.nextNumber) ? saved.nextNumber : 1;
      return saved;
    } catch (error) {
      return seedState();
    }
  }

  window.SBStore = {
    KEY,
    COUNTER_COUNT,
    seedState,
    loadState,
    save
  };
})();
