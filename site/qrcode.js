/*
 * Small QR Code Model 2 encoder for the GB pairing web page.
 * Byte mode, ECC level M, versions 1-8, up to 152 UTF-8 bytes.
 */
(function (global) {
    "use strict";

    var MAX_VERSION = 8;
    var MAX_CODEWORDS = 242;
    var MAX_BLOCKS = 4;
    var MAX_BLOCK_DATA = 44;
    var MAX_EC = 26;
    var QUIET_ZONE = 4;
    var MAX_PAYLOAD_BYTES = 152;

    /* Versions 1..8, ECC level M. */
    var TOTAL_CODEWORDS = [0, 26, 44, 70, 100, 134, 172, 196, 242];
    var ECC_CODEWORDS = [0, 10, 16, 26, 18, 24, 16, 18, 22];
    var NUM_BLOCKS = [0, 1, 1, 1, 2, 2, 4, 4, 4];
    var ALIGN_COUNT = [0, 0, 2, 2, 2, 2, 2, 3, 3];
    var ALIGN_POS = [
        [0, 0, 0],
        [0, 0, 0],
        [6, 18, 0],
        [6, 22, 0],
        [6, 26, 0],
        [6, 30, 0],
        [6, 34, 0],
        [6, 22, 38],
        [6, 24, 42]
    ];

    var gfExp = new Array(512);
    var gfLog = new Array(256);
    var gfReady = false;

    function gfInit() {
        if (gfReady) return;
        var x = 1;
        for (var i = 0; i < 255; i++) {
            gfExp[i] = x;
            gfLog[x] = i;
            x <<= 1;
            if ((x & 0x100) !== 0) x ^= 0x11d;
        }
        for (var j = 255; j < 512; j++) gfExp[j] = gfExp[j - 255];
        gfLog[0] = 0;
        gfReady = true;
    }

    function gfMul(a, b) {
        if (a === 0 || b === 0) return 0;
        return gfExp[gfLog[a] + gfLog[b]];
    }

    function rsGenerator(ecLen) {
        var poly = new Array(MAX_EC + 1).fill(0);
        poly[0] = 1;
        var len = 1;
        for (var i = 0; i < ecLen; i++) {
            var next = new Array(MAX_EC + 1).fill(0);
            var root = gfExp[i];
            for (var j = 0; j < len; j++) {
                next[j] ^= gfMul(poly[j], root);
                next[j + 1] ^= poly[j];
            }
            poly = next;
            len++;
        }
        var genHigh = new Array(ecLen + 1);
        for (var k = 0; k <= ecLen; k++) genHigh[k] = poly[ecLen - k];
        return genHigh;
    }

    function rsCompute(data, ecLen) {
        var genHigh = rsGenerator(ecLen);
        var rem = new Array(ecLen).fill(0);
        for (var i = 0; i < data.length; i++) {
            var factor = data[i] ^ rem[0];
            for (var j = 0; j + 1 < ecLen; j++) rem[j] = rem[j + 1];
            rem[ecLen - 1] = 0;
            if (factor !== 0) {
                for (var k = 0; k < ecLen; k++) {
                    rem[k] ^= gfMul(genHigh[k + 1], factor);
                }
            }
        }
        return rem;
    }

    function chooseVersion(payloadLen) {
        for (var v = 1; v <= MAX_VERSION; v++) {
            var dataCodewords =
                TOTAL_CODEWORDS[v] - NUM_BLOCKS[v] * ECC_CODEWORDS[v];
            var capacity = Math.floor((dataCodewords * 8 - 12) / 8);
            if (payloadLen <= capacity) return v;
        }
        return 0;
    }

    function putBits(buffer, state, bitCap, value, count) {
        for (var i = 0; i < count; i++) {
            if (state.pos >= bitCap) return;
            var shift = count - 1 - i;
            var bit = (value >>> shift) & 1;
            if (bit !== 0) {
                buffer[Math.floor(state.pos / 8)] |=
                    1 << (7 - (state.pos % 8));
            }
            state.pos++;
        }
    }

    function buildDataCodewords(bytes, dataLen) {
        var out = new Array(dataLen).fill(0);
        var bitCap = dataLen * 8;
        var state = { pos: 0 };
        putBits(out, state, bitCap, 0x4, 4); /* byte mode */
        putBits(out, state, bitCap, bytes.length, 8);
        for (var i = 0; i < bytes.length; i++) {
            putBits(out, state, bitCap, bytes[i], 8);
        }
        var remaining = bitCap - state.pos;
        putBits(out, state, bitCap, 0, Math.min(remaining, 4));
        state.pos = (state.pos + 7) & ~7;
        var idx = state.pos / 8;
        var pad = 0xec;
        while (idx < dataLen) {
            out[idx++] = pad;
            pad = pad === 0xec ? 0x11 : 0xec;
        }
        return out;
    }

    function buildCodewords(data, dataLen, version) {
        var blocks = NUM_BLOCKS[version];
        var ecLen = ECC_CODEWORDS[version];
        var shortLen = Math.floor(dataLen / blocks);
        var longCount = dataLen % blocks;
        var shortCount = blocks - longCount;

        var blockData = [];
        var blockEcc = [];
        var blockLen = [];
        var pos = 0;
        for (var b = 0; b < blocks; b++) {
            var blen = shortLen + (b >= shortCount ? 1 : 0);
            blockLen.push(blen);
            var chunk = data.slice(pos, pos + blen);
            pos += blen;
            blockData.push(chunk);
            blockEcc.push(rsCompute(chunk, ecLen));
        }

        var out = [];
        var maxLen = shortLen + (longCount !== 0 ? 1 : 0);
        for (var i = 0; i < maxLen; i++) {
            for (var j = 0; j < blocks; j++) {
                if (i < blockLen[j]) out.push(blockData[j][i]);
            }
        }
        for (var e = 0; e < ecLen; e++) {
            for (var k = 0; k < blocks; k++) out.push(blockEcc[k][e]);
        }
        return out;
    }

    function makeGrid(size) {
        var grid = new Array(size);
        for (var i = 0; i < size; i++) grid[i] = new Uint8Array(size);
        return grid;
    }

    function makeMatrix(size) {
        return {
            size: size,
            modules: makeGrid(size),
            func: makeGrid(size)
        };
    }

    function setFunc(q, y, x, dark) {
        q.func[y][x] = 1;
        q.modules[y][x] = dark ? 1 : 0;
    }

    function drawFinder(q, top, left) {
        var size = q.size;
        for (var dy = -1; dy <= 7; dy++) {
            for (var dx = -1; dx <= 7; dx++) {
                var y = top + dy;
                var x = left + dx;
                if (y < 0 || y >= size || x < 0 || x >= size) continue;
                var dark = false;
                if (dy >= 0 && dy <= 6 && dx >= 0 && dx <= 6) {
                    if (dy === 0 || dy === 6 || dx === 0 || dx === 6) {
                        dark = true;
                    } else if (dy >= 2 && dy <= 4 && dx >= 2 && dx <= 4) {
                        dark = true;
                    }
                }
                setFunc(q, y, x, dark);
            }
        }
    }

    function drawAlignment(q, cy, cx) {
        for (var dy = -2; dy <= 2; dy++) {
            for (var dx = -2; dx <= 2; dx++) {
                var dist = Math.max(Math.abs(dy), Math.abs(dx));
                setFunc(q, cy + dy, cx + dx, dist !== 1);
            }
        }
    }

    function formatBits(mask) {
        /* ECC level M has format indicator 00, so data is just the mask. */
        var data = mask & 7;
        var rem = data;
        for (var i = 0; i < 10; i++) {
            rem = (rem << 1) ^ ((rem >>> 9) * 0x537);
        }
        return ((data << 10) | rem) ^ 0x5412;
    }

    function versionBits(version) {
        var rem = version;
        for (var i = 0; i < 12; i++) {
            rem = (rem << 1) ^ ((rem >>> 11) * 0x1f25);
        }
        return (version << 12) | rem;
    }

    function drawFormat(q, mask) {
        var bits = formatBits(mask);
        var size = q.size;
        var i;
        for (i = 0; i <= 5; i++) {
            setFunc(q, i, 8, ((bits >>> i) & 1) !== 0);
        }
        setFunc(q, 7, 8, ((bits >>> 6) & 1) !== 0);
        setFunc(q, 8, 8, ((bits >>> 7) & 1) !== 0);
        setFunc(q, 8, 7, ((bits >>> 8) & 1) !== 0);
        for (i = 9; i < 15; i++) {
            setFunc(q, 8, 14 - i, ((bits >>> i) & 1) !== 0);
        }
        for (i = 0; i < 8; i++) {
            setFunc(q, 8, size - 1 - i, ((bits >>> i) & 1) !== 0);
        }
        for (i = 8; i < 15; i++) {
            setFunc(q, size - 15 + i, 8, ((bits >>> i) & 1) !== 0);
        }
        setFunc(q, size - 8, 8, true); /* dark module */
    }

    function drawFunctionPatterns(q, version) {
        var size = q.size;
        var i, j;
        for (i = 0; i < size; i++) {
            setFunc(q, 6, i, (i & 1) === 0);
            setFunc(q, i, 6, (i & 1) === 0);
        }
        drawFinder(q, 0, 0);
        drawFinder(q, 0, size - 7);
        drawFinder(q, size - 7, 0);

        var alignN = ALIGN_COUNT[version];
        for (i = 0; i < alignN; i++) {
            for (j = 0; j < alignN; j++) {
                if (
                    (i === 0 && j === 0) ||
                    (i === 0 && j + 1 === alignN) ||
                    (i + 1 === alignN && j === 0)
                ) {
                    continue;
                }
                drawAlignment(q, ALIGN_POS[version][i], ALIGN_POS[version][j]);
            }
        }

        if (version >= 7) {
            var bits = versionBits(version);
            for (i = 0; i < 18; i++) {
                var dark = ((bits >>> i) & 1) !== 0;
                var a = size - 11 + (i % 3);
                var b = Math.floor(i / 3);
                setFunc(q, b, a, dark);
                setFunc(q, a, b, dark);
            }
        }
        drawFormat(q, 0);
    }

    function maskBit(mask, x, y) {
        switch (mask) {
        case 0: return ((x + y) & 1) === 0;
        case 1: return (y & 1) === 0;
        case 2: return x % 3 === 0;
        case 3: return (x + y) % 3 === 0;
        case 4: return (Math.floor(x / 3) + Math.floor(y / 2)) % 2 === 0;
        case 5: return ((x * y) % 2) + ((x * y) % 3) === 0;
        case 6: return (((x * y) % 2) + ((x * y) % 3)) % 2 === 0;
        default: return (((x + y) % 2) + ((x * y) % 3)) % 2 === 0;
        }
    }

    function placeData(q, codewords, mask) {
        var size = q.size;
        var dataBits = codewords.length * 8;
        var bitIndex = 0;
        for (var right = size - 1; right >= 1; right -= 2) {
            if (right === 6) right = 5;
            var upward = (((right + 1) & 2) === 0);
            for (var vert = 0; vert < size; vert++) {
                for (var j = 0; j < 2; j++) {
                    var x = right - j;
                    var y = upward ? size - 1 - vert : vert;
                    if (q.func[y][x] !== 0) continue;
                    var bit = false;
                    if (bitIndex < dataBits) {
                        var byte = codewords[bitIndex >>> 3];
                        bit = ((byte >>> (7 - (bitIndex & 7))) & 1) !== 0;
                    }
                    if (maskBit(mask, x, y)) bit = !bit;
                    q.modules[y][x] = bit ? 1 : 0;
                    bitIndex++;
                }
            }
        }
    }

    function runPenalty(values) {
        var score = 0;
        var run = 1;
        for (var i = 1; i < values.length; i++) {
            if (values[i] === values[i - 1]) {
                run++;
            } else {
                if (run >= 5) score += 3 + (run - 5);
                run = 1;
            }
        }
        if (run >= 5) score += 3 + (run - 5);
        return score;
    }

    function penalty(q) {
        var size = q.size;
        var score = 0;
        var x, y, k;
        var line = new Uint8Array(size);
        for (y = 0; y < size; y++) {
            for (x = 0; x < size; x++) line[x] = q.modules[y][x];
            score += runPenalty(line);
        }
        for (x = 0; x < size; x++) {
            for (y = 0; y < size; y++) line[y] = q.modules[y][x];
            score += runPenalty(line);
        }
        for (y = 0; y + 1 < size; y++) {
            for (x = 0; x + 1 < size; x++) {
                var v = q.modules[y][x];
                if (
                    v === q.modules[y][x + 1] &&
                    v === q.modules[y + 1][x] &&
                    v === q.modules[y + 1][x + 1]
                ) {
                    score += 3;
                }
            }
        }
        for (y = 0; y < size; y++) {
            for (x = 0; x + 11 <= size; x++) {
                var win = 0;
                for (k = 0; k < 11; k++) {
                    win = (win << 1) | q.modules[y][x + k];
                }
                if (win === 0x5d0 || win === 0x05d) score += 40;
            }
        }
        for (x = 0; x < size; x++) {
            for (y = 0; y + 11 <= size; y++) {
                var col = 0;
                for (k = 0; k < 11; k++) {
                    col = (col << 1) | q.modules[y + k][x];
                }
                if (col === 0x5d0 || col === 0x05d) score += 40;
            }
        }
        var dark = 0;
        for (y = 0; y < size; y++) {
            for (x = 0; x < size; x++) dark += q.modules[y][x];
        }
        var total = size * size;
        var diff = Math.abs(dark * 20 - total * 10);
        score += Math.ceil(diff / total) * 10;
        return score;
    }

    function cloneMatrix(q) {
        var copy = makeMatrix(q.size);
        for (var y = 0; y < q.size; y++) {
            copy.modules[y] = q.modules[y].slice();
            copy.func[y] = q.func[y].slice();
        }
        return copy;
    }

    function utf8Bytes(text) {
        var bytes = [];
        for (var i = 0; i < text.length; i++) {
            var code = text.codePointAt(i);
            if (code > 0xffff) i++;
            if (code < 0x80) {
                bytes.push(code);
            } else if (code < 0x800) {
                bytes.push(0xc0 | (code >> 6), 0x80 | (code & 0x3f));
            } else if (code < 0x10000) {
                bytes.push(
                    0xe0 | (code >> 12),
                    0x80 | ((code >> 6) & 0x3f),
                    0x80 | (code & 0x3f)
                );
            } else {
                bytes.push(
                    0xf0 | (code >> 18),
                    0x80 | ((code >> 12) & 0x3f),
                    0x80 | ((code >> 6) & 0x3f),
                    0x80 | (code & 0x3f)
                );
            }
        }
        return bytes;
    }

    function encodeMatrix(bytes) {
        gfInit();
        var version = chooseVersion(bytes.length);
        if (version === 0) return null;
        var blocks = NUM_BLOCKS[version];
        var ecLen = ECC_CODEWORDS[version];
        var dataLen = TOTAL_CODEWORDS[version] - blocks * ecLen;
        var data = buildDataCodewords(bytes, dataLen);
        var codewords = buildCodewords(data, dataLen, version);

        var rawSize = 17 + 4 * version;
        var base = makeMatrix(rawSize);
        drawFunctionPatterns(base, version);

        var best = null;
        var bestScore = 0;
        for (var mask = 0; mask < 8; mask++) {
            var candidate = cloneMatrix(base);
            placeData(candidate, codewords, mask);
            drawFormat(candidate, mask);
            var score = penalty(candidate);
            if (best === null || score < bestScore) {
                best = candidate;
                bestScore = score;
            }
        }

        var dim = rawSize + QUIET_ZONE * 2;
        var modules = makeGrid(dim);
        for (var y = 0; y < rawSize; y++) {
            for (var x = 0; x < rawSize; x++) {
                modules[y + QUIET_ZONE][x + QUIET_ZONE] = best.modules[y][x];
            }
        }
        return { version: version, size: dim, modules: modules };
    }

    function encode(text) {
        if (typeof text !== "string") throw new TypeError("text must be a string");
        var bytes = utf8Bytes(text);
        if (bytes.length > MAX_PAYLOAD_BYTES) {
            throw new RangeError(
                "payload too long: " + bytes.length + " bytes (max " +
                MAX_PAYLOAD_BYTES + ")"
            );
        }
        var result = encodeMatrix(bytes);
        if (!result) throw new RangeError("payload does not fit a QR version 1-8 code");
        result.bytes = bytes.length;
        return result;
    }

    var api = {
        encode: encode,
        maxPayloadBytes: MAX_PAYLOAD_BYTES
    };
    if (typeof module !== "undefined" && module.exports) {
        module.exports = api;
    }
    if (global) global.GBQR = api;
})(typeof window !== "undefined" ? window : null);
