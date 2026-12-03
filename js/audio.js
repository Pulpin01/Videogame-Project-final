(function () {
  "use strict";

  const AudioSys = {
    ctx: null,
    muted: false,
    currentTrack: null,
    bgmTimer: null,
    stepIndex: 0,
    masterGain: null,

    init() {
      if (!this.ctx) {
        const AudioCtx = window.AudioContext || window.webkitAudioContext;
        if (!AudioCtx) return;
        this.ctx = new AudioCtx();
        this.masterGain = this.ctx.createGain();
        this.masterGain.gain.value = this.muted ? 0 : 0.25;
        this.masterGain.connect(this.ctx.destination);
      }
      if (this.ctx && this.ctx.state === "suspended") {
        this.ctx.resume().catch(() => {});
      }
    },

    toggleMute() {
      this.muted = !this.muted;
      if (this.masterGain && this.ctx) {
        this.masterGain.gain.setTargetAtTime(this.muted ? 0 : 0.25, this.ctx.currentTime, 0.02);
      }
      return this.muted;
    },

    tone(freq, duration, type = "square", volume = 0.25, slideTo = null, delay = 0) {
      if (this.muted || !this.ctx || !this.masterGain) return;
      const now = this.ctx.currentTime + delay;
      const osc = this.ctx.createOscillator();
      const gain = this.ctx.createGain();
      osc.type = type;
      osc.frequency.setValueAtTime(freq, now);
      if (slideTo !== null) {
        osc.frequency.exponentialRampToValueAtTime(Math.max(20, slideTo), now + duration);
      }
      gain.gain.setValueAtTime(0.001, now);
      gain.gain.linearRampToValueAtTime(volume, now + 0.01);
      gain.gain.exponentialRampToValueAtTime(0.001, now + duration);
      osc.connect(gain);
      gain.connect(this.masterGain);
      osc.start(now);
      osc.stop(now + duration + 0.02);
    },

    noise(duration, volume = 0.2, delay = 0) {
      if (this.muted || !this.ctx || !this.masterGain) return;
      const sampleRate = this.ctx.sampleRate;
      const length = Math.floor(sampleRate * duration);
      const buffer = this.ctx.createBuffer(1, length, sampleRate);
      const data = buffer.getChannelData(0);
      for (let i = 0; i < length; i++) {
        data[i] = Math.random() * 2 - 1;
      }
      const src = this.ctx.createBufferSource();
      src.buffer = buffer;
      const gain = this.ctx.createGain();
      const now = this.ctx.currentTime + delay;
      gain.gain.setValueAtTime(volume, now);
      gain.gain.exponentialRampToValueAtTime(0.001, now + duration);
      src.connect(gain);
      gain.connect(this.masterGain);
      src.start(now);
    },

    sfx: {
      move() {
        AudioSys.tone(520, 0.045, "square", 0.14);
      },
      select() {
        AudioSys.tone(660, 0.06, "square", 0.18);
        AudioSys.tone(880, 0.08, "square", 0.18, null, 0.045);
      },
      cancel() {
        AudioSys.tone(420, 0.06, "square", 0.15, 240);
      },
      blip(voice = "default") {
        const pitches = {
          default: 390,
          vesper: 280,
          cryo: 210,
          malakor: 145,
          enemy: 460,
          npc: 510
        };
        const base = pitches[voice] || 390;
        const jitter = (Math.random() - 0.5) * 35;
        AudioSys.tone(base + jitter, 0.032, voice === "malakor" ? "sawtooth" : "square", 0.11);
      },
      slash() {
        AudioSys.noise(0.12, 0.28);
        AudioSys.tone(740, 0.14, "sawtooth", 0.22, 180);
      },
      hit() {
        AudioSys.noise(0.18, 0.35);
        AudioSys.tone(160, 0.18, "sawtooth", 0.35, 55);
      },
      hurt() {
        AudioSys.tone(240, 0.08, "sawtooth", 0.32, 95);
        AudioSys.tone(140, 0.14, "square", 0.28, 70, 0.05);
      },
      heal() {
        AudioSys.tone(523.25, 0.09, "triangle", 0.25, null, 0);
        AudioSys.tone(659.25, 0.09, "triangle", 0.25, null, 0.07);
        AudioSys.tone(783.99, 0.14, "triangle", 0.28, null, 0.14);
      },
      spare() {
        const notes = [523.25, 659.25, 783.99, 1046.5];
        notes.forEach((n, i) => AudioSys.tone(n, 0.14, "triangle", 0.22, null, i * 0.06));
      },
      save() {
        const notes = [440, 554.37, 659.25, 880];
        notes.forEach((n, i) => AudioSys.tone(n, 0.16, "sine", 0.26, null, i * 0.07));
      },
      encounter() {
        AudioSys.tone(600, 0.06, "square", 0.22, null, 0);
        AudioSys.tone(820, 0.06, "square", 0.22, null, 0.06);
        AudioSys.tone(980, 0.12, "square", 0.24, null, 0.12);
      },
      levelUp() {
        const notes = [523.25, 587.33, 659.25, 783.99, 1046.5];
        notes.forEach((n, i) => AudioSys.tone(n, 0.18, "square", 0.22, null, i * 0.08));
      },
      jump() {
        AudioSys.tone(290, 0.09, "square", 0.14, 520);
      },
      graze() {
        AudioSys.tone(1100, 0.03, "triangle", 0.08);
      }
    },

    TRACKS: {
      ruins: {
        tempoMs: 250,
        wave: "triangle",
        bassWave: "sine",
        melody: [293.66, 349.23, 440, 392, 349.23, 329.63, 293.66, 0, 293.66, 349.23, 440, 523.25, 440, 392, 349.23, 0],
        bass: [146.83, 0, 146.83, 0, 174.61, 0, 130.81, 0, 146.83, 0, 174.61, 0, 164.81, 0, 146.83, 0]
      },
      cavern: {
        tempoMs: 230,
        wave: "sine",
        bassWave: "triangle",
        melody: [329.63, 493.88, 440, 392, 329.63, 0, 293.66, 329.63, 392, 587.33, 523.25, 493.88, 440, 0, 392, 0],
        bass: [164.81, 164.81, 0, 146.83, 130.81, 130.81, 0, 146.83, 164.81, 164.81, 0, 196, 174.61, 0, 146.83, 0]
      },
      throne: {
        tempoMs: 220,
        wave: "sawtooth",
        bassWave: "square",
        melody: [220, 261.63, 329.63, 311.13, 293.66, 261.63, 220, 0, 220, 329.63, 440, 415.3, 392, 329.63, 293.66, 0],
        bass: [110, 0, 110, 110, 130.81, 0, 123.47, 0, 110, 0, 146.83, 0, 130.81, 0, 98, 0]
      },
      battle: {
        tempoMs: 145,
        wave: "square",
        bassWave: "triangle",
        melody: [392, 0, 440, 493.88, 523.25, 0, 493.88, 440, 392, 329.63, 392, 0, 440, 392, 329.63, 293.66],
        bass: [196, 196, 220, 220, 261.63, 261.63, 196, 196, 164.81, 164.81, 196, 196, 146.83, 146.83, 164.81, 196]
      },
      boss: {
        tempoMs: 120,
        wave: "sawtooth",
        bassWave: "square",
        melody: [440, 440, 523.25, 493.88, 440, 392, 440, 523.25, 587.33, 523.25, 493.88, 440, 392, 440, 493.88, 659.25],
        bass: [110, 220, 110, 220, 130.81, 261.63, 130.81, 261.63, 146.83, 293.66, 146.83, 293.66, 123.47, 246.94, 164.81, 329.63]
      }
    },

    playMusic(trackName) {
      if (this.currentTrack === trackName) return;
      this.stopMusic();
      const track = this.TRACKS[trackName];
      if (!track) return;
      this.currentTrack = trackName;
      this.stepIndex = 0;

      const tick = () => {
        if (this.currentTrack !== trackName) return;
        const idx = this.stepIndex % track.melody.length;
        const mNote = track.melody[idx];
        const bNote = track.bass[idx];
        if (mNote > 0) {
          this.tone(mNote, (track.tempoMs / 1000) * 0.85, track.wave, 0.08);
        }
        if (bNote > 0) {
          this.tone(bNote, (track.tempoMs / 1000) * 0.9, track.bassWave, 0.06);
        }
        this.stepIndex++;
      };

      tick();
      this.bgmTimer = setInterval(tick, track.tempoMs);
    },

    stopMusic() {
      this.currentTrack = null;
      if (this.bgmTimer) {
        clearInterval(this.bgmTimer);
        this.bgmTimer = null;
      }
    }
  };

  window.Underfall = window.Underfall || {};
  window.Underfall.Audio = AudioSys;
})();
