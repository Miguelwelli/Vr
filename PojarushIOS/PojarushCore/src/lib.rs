//! PojarushCore: the portable native core of the Pojarush iOS launcher.
//!
//! Everything here is platform-independent Rust (std only, no crates), bundled
//! as a static library inside an XCFramework for iOS (arm64) and exposed to
//! Swift through the C ABI in `include/pojarush_core.h`. The same code builds
//! and is tested on the host (`cargo test`), which is what CI does before
//! cross-compiling it for `aarch64-apple-ios`.
//!
//! Contents:
//! - `offline_uuid`: Mojang's offline-mode UUID (UUIDv3 of the player name),
//!   used for offline accounts exactly as the Android launcher derives them.
//! - `controls_error`: a structural check for Pojarush touch-layout JSON
//!   (`{"pojarush": 1, "name": ..., "buttons": [...], ...}`), the format the
//!   Android app reads/writes in `controls/*.json`.
//! - A self-contained MD5 (RFC 1321), needed for the offline UUID.

use std::ffi::{CStr, CString};
use std::os::raw::c_char;

// ---------------------------------------------------------------------------
// MD5 (RFC 1321)
// ---------------------------------------------------------------------------

const MD5_S: [u32; 64] = [
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21,
];

const MD5_K: [u32; 64] = [
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
];

fn md5(input: &[u8]) -> [u8; 16] {
    let bit_len = (input.len() as u64).wrapping_mul(8);
    let mut msg = input.to_vec();
    msg.push(0x80);
    while msg.len() % 64 != 56 {
        msg.push(0);
    }
    msg.extend_from_slice(&bit_len.to_le_bytes());

    let (mut a0, mut b0, mut c0, mut d0): (u32, u32, u32, u32) =
        (0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476);

    for chunk in msg.chunks_exact(64) {
        let mut m = [0u32; 16];
        for i in 0..16 {
            m[i] = u32::from_le_bytes([
                chunk[i * 4],
                chunk[i * 4 + 1],
                chunk[i * 4 + 2],
                chunk[i * 4 + 3],
            ]);
        }
        let (mut a, mut b, mut c, mut d) = (a0, b0, c0, d0);
        for i in 0..64 {
            let (f, g) = match i / 16 {
                0 => ((b & c) | (!b & d), i),
                1 => ((d & b) | (!d & c), (5 * i + 1) % 16),
                2 => (b ^ c ^ d, (3 * i + 5) % 16),
                _ => (c ^ (b | !d), (7 * i) % 16),
            };
            let tmp = f
                .wrapping_add(a)
                .wrapping_add(MD5_K[i])
                .wrapping_add(m[g]);
            a = d;
            d = c;
            c = b;
            b = b.wrapping_add(tmp.rotate_left(MD5_S[i]));
        }
        a0 = a0.wrapping_add(a);
        b0 = b0.wrapping_add(b);
        c0 = c0.wrapping_add(c);
        d0 = d0.wrapping_add(d);
    }

    let mut out = [0u8; 16];
    out[0..4].copy_from_slice(&a0.to_le_bytes());
    out[4..8].copy_from_slice(&b0.to_le_bytes());
    out[8..12].copy_from_slice(&c0.to_le_bytes());
    out[12..16].copy_from_slice(&d0.to_le_bytes());
    out
}

// ---------------------------------------------------------------------------
// Offline UUID
// ---------------------------------------------------------------------------

/// Mojang offline UUID for `name`: UUIDv3 (MD5 of "OfflinePlayer:<name>").
pub fn offline_uuid(name: &str) -> String {
    let mut bytes = md5(format!("OfflinePlayer:{name}").as_bytes());
    bytes[6] = (bytes[6] & 0x0f) | 0x30; // version 3
    bytes[8] = (bytes[8] & 0x3f) | 0x80; // RFC 4122 variant
    let hex: String = bytes.iter().map(|b| format!("{b:02x}")).collect();
    format!(
        "{}-{}-{}-{}-{}",
        &hex[0..8],
        &hex[8..12],
        &hex[12..16],
        &hex[16..20],
        &hex[20..32]
    )
}

// ---------------------------------------------------------------------------
// Control-layout validation
// ---------------------------------------------------------------------------

/// Returns `Some(message)` describing the first problem with a Pojarush
/// touch-layout document, or `None` if it is structurally acceptable:
/// a JSON object carrying `"pojarush"`, a `"name"` and a `"buttons"` array,
/// with balanced braces/brackets outside strings.
pub fn controls_error(json: &str) -> Option<String> {
    let trimmed = json.trim();
    if trimmed.is_empty() {
        return Some("empty document".to_string());
    }
    if !trimmed.starts_with('{') {
        return Some("document is not a JSON object".to_string());
    }
    let mut depth: i32 = 0;
    let mut in_string = false;
    let mut escaped = false;
    for ch in trimmed.chars() {
        if in_string {
            if escaped {
                escaped = false;
            } else if ch == '\\' {
                escaped = true;
            } else if ch == '"' {
                in_string = false;
            }
            continue;
        }
        match ch {
            '"' => in_string = true,
            '{' | '[' => depth += 1,
            '}' | ']' => {
                depth -= 1;
                if depth < 0 {
                    return Some("unbalanced brackets".to_string());
                }
            }
            _ => {}
        }
    }
    if in_string {
        return Some("unterminated string".to_string());
    }
    if depth != 0 {
        return Some("unbalanced brackets".to_string());
    }
    for key in ["\"pojarush\"", "\"name\"", "\"buttons\""] {
        if !trimmed.contains(key) {
            return Some(format!("missing {key}"));
        }
    }
    None
}

// ---------------------------------------------------------------------------
// C ABI
// ---------------------------------------------------------------------------

fn to_cstring(s: &str) -> *mut c_char {
    CString::new(s).map(|c| c.into_raw()).unwrap_or(std::ptr::null_mut())
}

fn from_cstr(p: *const c_char) -> Option<String> {
    if p.is_null() {
        return None;
    }
    // SAFETY: callers (Swift) pass NUL-terminated UTF-8 or NULL, which we checked.
    unsafe { CStr::from_ptr(p) }.to_str().ok().map(|s| s.to_string())
}

#[no_mangle]
pub extern "C" fn pojarush_version() -> *mut c_char {
    to_cstring(env!("CARGO_PKG_VERSION"))
}

#[no_mangle]
pub extern "C" fn pojarush_offline_uuid(name: *const c_char) -> *mut c_char {
    match from_cstr(name) {
        Some(n) if !n.is_empty() => to_cstring(&offline_uuid(&n)),
        _ => std::ptr::null_mut(),
    }
}

#[no_mangle]
pub extern "C" fn pojarush_controls_error(json: *const c_char) -> *mut c_char {
    match from_cstr(json) {
        Some(text) => match controls_error(&text) {
            Some(message) => to_cstring(&message),
            None => std::ptr::null_mut(),
        },
        None => to_cstring("null document"),
    }
}

#[no_mangle]
pub extern "C" fn pojarush_free_string(s: *mut c_char) {
    if s.is_null() {
        return;
    }
    // SAFETY: `s` came from CString::into_raw above.
    unsafe {
        let _ = CString::from_raw(s);
    }
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;

    fn hex(bytes: &[u8]) -> String {
        bytes.iter().map(|b| format!("{b:02x}")).collect()
    }

    #[test]
    fn md5_rfc1321_vectors() {
        assert_eq!(hex(&md5(b"")), "d41d8cd98f00b204e9800998ecf8427e");
        assert_eq!(hex(&md5(b"abc")), "900150983cd24fb0d6963f7d28e17f72");
        assert_eq!(
            hex(&md5(b"The quick brown fox jumps over the lazy dog")),
            "9e107d9d372bb6826bd81d3542a419d6"
        );
    }

    #[test]
    fn offline_uuid_known_names() {
        // Cross-checked against Python hashlib.md5("OfflinePlayer:<name>").
        assert_eq!(offline_uuid("Notch"), "b50ad385-829d-3141-a216-7e7d7539ba7f");
        assert_eq!(offline_uuid("Player"), "a01e3843-e521-3998-958a-f459800e4d11");
        assert_eq!(
            offline_uuid("Wanders_Test3"),
            "abc1c9fd-605e-379b-8820-14d4b1b48373"
        );
    }

    #[test]
    fn controls_accepts_layout() {
        let ok = r#"{"pojarush":1,"name":"Pojarush (default)","buttons":[{"id":"jump","text":"A"}]}"#;
        assert_eq!(controls_error(ok), None);
    }

    #[test]
    fn controls_rejects_broken_layouts() {
        assert!(controls_error("").is_some());
        assert!(controls_error("[1,2,3]").is_some());
        assert!(controls_error(r#"{"pojarush":1,"name":"x"}"#).is_some()); // no buttons
        assert!(controls_error(r#"{"pojarush":1,"name":"x","buttons":["#).is_some()); // unbalanced
        assert!(controls_error(r#"{"pojarush":1,"name":"x,"buttons":[]}"#).is_some()); // odd quotes
    }
}
