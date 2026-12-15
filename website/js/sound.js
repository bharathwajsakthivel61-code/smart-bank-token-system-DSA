/* SmartBank announcement sound.
   - A soft three-note chime generated with the Web Audio API (no audio files).
   - A spoken announcement using the browser's speech synthesis.
   - Remembered on/off preference, so the TV and the desk stay consistent.

   Browsers block audio until the page has been clicked once, so this module
   also unlocks the audio context on the first pointer interaction. */

(() => {
  'use strict';

  const SOUND_KEY = 'smartbank.sound.v1';
  const VOICE_LANG = 'en-IN';

  const state = {
    enabled: readPreference(),
    ctx: null,
    voice: null
  };

  function readPreference() {
    try {
      return localStorage.getItem(SOUND_KEY) !== 'off';
    } catch (error) {
      return true;
    }
  }

  function writePreference(enabled) {
    try {
      localStorage.setItem(SOUND_KEY, enabled ? 'on' : 'off');
    } catch (error) {
      /* ignore storage errors, the toggle still works for this page */
    }
  }

  /* ------------------------------- chime -------------------------------- */

  function ensureContext() {
    if (state.ctx) {
      if (state.ctx.state === 'suspended') {
        state.ctx.resume().catch(() => {});
      }
      return state.ctx;
    }
    const AudioContextClass = window.AudioContext || window.webkitAudioContext;
    if (!AudioContextClass) {
      return null;
    }
    try {
      state.ctx = new AudioContextClass();
    } catch (error) {
      return null;
    }
    return state.ctx;
  }

  function unlock() {
    const ctx = ensureContext();
    if (ctx && ctx.state === 'suspended') {
      ctx.resume().catch(() => {});
    }
    primeVoice();
  }

  function chime() {
    if (!state.enabled) {
      return;
    }
    const ctx = ensureContext();
    if (!ctx) {
      return;
    }
    if (ctx.state === 'suspended') {
      ctx.resume().catch(() => {});
    }

    const start = ctx.currentTime + 0.02;
    const notes = [1046.5, 1318.51, 1567.98];

    notes.forEach((frequency, index) => {
      const oscillator = ctx.createOscillator();
      const gain = ctx.createGain();
      const at = start + index * 0.17;

      oscillator.type = index === notes.length - 1 ? 'sine' : 'triangle';
      oscillator.frequency.setValueAtTime(frequency, at);

      gain.gain.setValueAtTime(0.0001, at);
      gain.gain.exponentialRampToValueAtTime(0.16, at + 0.025);
      gain.gain.exponentialRampToValueAtTime(0.0001, at + 0.95);

      oscillator.connect(gain);
      gain.connect(ctx.destination);
      oscillator.start(at);
      oscillator.stop(at + 1.05);
    });
  }

  /* ------------------------------- voice -------------------------------- */

  function primeVoice() {
    if (!('speechSynthesis' in window)) {
      return;
    }
    try {
      const warmUp = new SpeechSynthesisUtterance(' ');
      warmUp.volume = 0;
      window.speechSynthesis.speak(warmUp);
      window.speechSynthesis.cancel();
    } catch (error) {
      /* speech is optional */
    }
    pickVoice();
  }

  function pickVoice() {
    if (!('speechSynthesis' in window)) {
      return;
    }
    const voices = window.speechSynthesis.getVoices();
    if (!voices.length) {
      return;
    }
    state.voice =
      voices.find((voice) => new RegExp(VOICE_LANG, 'i').test(voice.lang)) ||
      voices.find((voice) => /^en[-_]GB/i.test(voice.lang)) ||
      voices.find((voice) => /^en/i.test(voice.lang)) ||
      null;
  }

  if ('speechSynthesis' in window) {
    pickVoice();
    window.speechSynthesis.onvoiceschanged = pickVoice;
  }

  function speak(text) {
    if (!state.enabled || !('speechSynthesis' in window)) {
      return;
    }
    try {
      if (!state.voice) {
        pickVoice();
      }
      const utterance = new SpeechSynthesisUtterance(text);
      if (state.voice) {
        utterance.voice = state.voice;
      }
      utterance.lang = state.voice ? state.voice.lang : 'en-IN';
      utterance.rate = 0.92;
      utterance.pitch = 1;
      utterance.volume = 1;

      window.speechSynthesis.cancel();
      window.speechSynthesis.speak(utterance);
    } catch (error) {
      /* speech is optional */
    }
  }

  /* ------------------------------ public API ---------------------------- */

  function setEnabled(enabled) {
    state.enabled = Boolean(enabled);
    writePreference(state.enabled);
    if (!state.enabled && 'speechSynthesis' in window) {
      try {
        window.speechSynthesis.cancel();
      } catch (error) {
        /* ignore */
      }
    }
    if (state.enabled) {
      unlock();
    }
  }

  function announceCall(tokenNumber, counterId) {
    if (!state.enabled) {
      return;
    }
    chime();
    const phrase = 'Token number ' + tokenNumber +
      '. Please proceed to counter ' + counterId + '.';
    setTimeout(() => speak(phrase), 850);
  }

  function test() {
    if (!state.enabled) {
      setEnabled(true);
    }
    unlock();
    chime();
    setTimeout(() => {
      speak('Announcements are ready. Token number 8, please proceed to counter 3.');
    }, 850);
  }

  document.addEventListener('pointerdown', unlock, { once: true, capture: true });

  window.SBSound = {
    get enabled() {
      return state.enabled;
    },
    setEnabled,
    unlock,
    chime,
    speak,
    announceCall,
    test
  };
})();
