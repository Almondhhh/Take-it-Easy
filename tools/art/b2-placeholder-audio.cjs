// 项目自制占位音：仅使用正弦振荡器，不包含采样或外部曲库。
const fs = require('node:fs');
const path = require('node:path');
const root = path.resolve(__dirname, '../../resources/assets/audio');
const sampleRate = 22050;
const tau = 2 * Math.PI;

function render(file, duration, notes) {
    const size = Math.round(sampleRate * duration);
    const samples = new Float64Array(size);
    for (const { start, length, pitch, gain } of notes) {
        const offset = Math.round(start * sampleRate);
        const count = Math.min(Math.round(length * sampleRate), size - offset);
        const hz = 440 * 2 ** ((pitch - 69) / 12);
        for (let i = 0; i < count; i++) {
            const time = i / sampleRate;
            const envelope = Math.min(1, time / 0.012, (count - i - 1) / (0.055 * sampleRate));
            samples[offset + i] += envelope * gain *
                (Math.sin(tau * hz * time) + 0.18 * Math.sin(tau * 2 * hz * time));
        }
    }
    const wav = Buffer.alloc(44 + 2 * size);
    wav.write('RIFF', 0);
    wav.writeUInt32LE(wav.length - 8, 4);
    wav.write('WAVEfmt ', 8);
    wav.writeUInt32LE(16, 16);
    wav.writeUInt16LE(1, 20);
    wav.writeUInt16LE(1, 22);
    wav.writeUInt32LE(sampleRate, 24);
    wav.writeUInt32LE(sampleRate * 2, 28);
    wav.writeUInt16LE(2, 32);
    wav.writeUInt16LE(16, 34);
    wav.write('data', 36);
    wav.writeUInt32LE(2 * size, 40);
    for (let i = 0; i < size; i++)
        wav.writeInt16LE(Math.round(Math.max(-1, Math.min(1, samples[i])) * 32767), 44 + i * 2);
    const output = path.join(root, file);
    fs.mkdirSync(path.dirname(output), { recursive: true });
    fs.writeFileSync(output, wav);
}

const effects = {
    ui_click: [72], serve: [67, 72, 76], error_soft: [52, 48], ready_chime: [72, 77],
    expired: [64, 59, 55], burn_warning: [76, 76], burn: [55, 49, 45], rush: [67, 74, 79],
    pickup: [79], cook_start: [60, 65], success: [60, 67, 72, 76], fail: [64, 60, 55]
};
for (const [name, pitches] of Object.entries(effects))
    render('sfx/' + name + '.wav', pitches.length * .11 + .12,
        pitches.map((pitch, i) => ({ pitch, start: i * .11, length: .19, gain: .21 })));

const music = {
    menu: [60, 64, 69, 67, 62, 65, 70, 65, 59, 62, 67, 64, 60, 64, 67, 72],
    kitchen: [65, 69, 72, 69, 67, 71, 74, 71, 64, 67, 72, 67, 60, 67, 69, 72]
};
for (const [name, pitches] of Object.entries(music)) {
    const beat = name === 'menu' ? .46 : .38;
    const notes = pitches.map((pitch, i) => ({ pitch, start: i * beat, length: beat * .85, gain: .12 }));
    for (let i = 0; i < pitches.length; i += 4)
        notes.push({ pitch: pitches[i] - 12, start: i * beat, length: beat * 2.6, gain: .075 });
    render('bgm/' + name + '.wav', pitches.length * beat, notes);
}
