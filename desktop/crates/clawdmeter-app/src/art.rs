//! The account portraits from the firmware and the tray icon rasterizer.
//!
//! Everywhere in the app Clawd is drawn at whole cells with no smoothing; the
//! tray icon is the one place he's point-sampled below one pixel per cell.

include!(concat!(env!("OUT_DIR"), "/clawd_idle.rs"));
use std::sync::{Arc, OnceLock};

include!(concat!(env!("OUT_DIR"), "/bit.rs"));

impl BitPose {
    fn image(self) -> image::RgbaImage {
        const BYTES: usize = IDLE_W * 8 * IDLE_H * 8 * 4;
        let pixels = include_bytes!(concat!(env!("OUT_DIR"), "/bit.rgba"));
        let start = self as usize * BYTES;
        image::RgbaImage::from_raw(IDLE_W as u32 * 8, IDLE_H as u32 * 8, pixels[start..start + BYTES].to_vec())
            .expect("validated art")
    }

    /// Cache each pose by its image ID, so a blink never allocates a
    /// second copy in the GPUI texture atlas.
    pub fn render(self) -> Arc<gpui::RenderImage> {
        static CACHE: [OnceLock<Arc<gpui::RenderImage>>; BIT_COUNT] = [const { OnceLock::new() }; BIT_COUNT];
        CACHE[self as usize]
            .get_or_init(|| {
                let mut bgra = self.image();
                for p in bgra.pixels_mut() {
                    p.0.swap(0, 2);
                }
                Arc::new(gpui::RenderImage::new(vec![image::Frame::new(bgra)]))
            })
            .clone()
    }
}

/// Both characters fit the same 24 × 16 slot.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Portrait {
    /// The official idle pose.
    Clawd,
    /// The inkblot and its current expression.
    Bit(BitPose),
}

impl Portrait {
    /// A fixed icon in the menu and the starting pose for the Overview.
    pub fn for_status(s: &crate::ipc::StatusSnapshot) -> Self {
        if !s.codex {
            return Self::Clawd;
        }
        use BitPose::*;
        Self::Bit(match s.tray_state() {
            TrayState::Attention => Alert,
            TrayState::Stale | TrayState::AuthError | TrayState::Searching => Sleep,
            TrayState::Connected if s.session_pct.max(s.week_pct) >= Some(100) => Limit,
            TrayState::Connected if s.activity > 0 || s.polling => Think,
            TrayState::Connected => Idle,
        })
    }

    /// The current expression and milliseconds until it changes. Skip
    /// repeated ticks and catch up directly when a window becomes visible.
    pub(crate) fn at_time(self, ms: u64) -> (Self, Option<u64>) {
        let clip = match self {
            Self::Bit(BitPose::Idle) => REST,
            Self::Bit(BitPose::Think) => WORK,
            Self::Bit(BitPose::Sleep) => NAP,
            _ => return (self, None),
        };
        let i = (ms / 100 % clip.len() as u64) as usize;
        let next = (1..clip.len()).find(|n| clip[(i + n) % clip.len()] != clip[i]);
        (Self::Bit(clip[i]), next.map(|n| n as u64 * 100 - ms % 100))
    }

    /// Straight RGBA for native menu images. Preserve whole cells for
    /// the original art and filter the felt texture at small sizes.
    pub fn rgba(self, width: usize, height: usize) -> Vec<u8> {
        if let Self::Bit(pose) = self {
            return image::imageops::resize(
                &pose.image(),
                width as u32,
                height as u32,
                image::imageops::FilterType::Lanczos3,
            )
            .into_raw();
        }
        let mut rgba = vec![0; width * height * 4];
        for (i, dst) in rgba.as_chunks_mut::<4>().0.iter_mut().enumerate() {
            let v = idle_cell(i % width * IDLE_W / width, i / width * IDLE_H / height);
            if v != 0 {
                let [_, r, g, b] = cell_rgb(v).to_be_bytes();
                *dst = [r, g, b, 255];
            }
        }
        rgba
    }
}

/// Palette index of a cell of the idle body (0 = transparent).
pub fn idle_cell(col: usize, row: usize) -> u8 {
    IDLE_CELLS[row * IDLE_W + col]
}

/// True when a palette entry is the eye ink (the converter's eyes are pure
/// black inside the body; index 0 is the background, not an eye).
pub fn is_eye(index: u8) -> bool {
    index != 0 && IDLE_PALETTE[index as usize] == 0
}

/// Colour of a palette index as 0xRRGGBB. Eyes are drawn in the theme's eye
/// ink (#141413) so they read on a black background as they do on the panel.
pub fn cell_rgb(index: u8) -> u32 {
    if is_eye(index) {
        EYE_INK
    } else {
        IDLE_PALETTE[index as usize]
    }
}

/// `--eye` in the design tokens.
pub const EYE_INK: u32 = 0x141413;

/// What the tray icon shows.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum TrayState {
    /// Fresh data reaching the device.
    Connected,
    /// No fresh data for `DATA_FRESH_MS` (90 s) or the polls are failing.
    Stale,
    /// Looking for the device (or Bluetooth is off).
    Searching,
    /// The `claude` CLI is logged out.
    AuthError,
    /// A session is waiting for the user: full-colour Clawd, no dot.
    Attention,
}

impl TrayState {
    /// Dot colour, 0xRRGGBB (None for attention).
    pub fn dot(self) -> Option<u32> {
        match self {
            TrayState::Connected => Some(0x788c5d),
            TrayState::Stale => Some(0xd4a24c),
            TrayState::Searching => Some(0x7a7870),
            TrayState::AuthError => Some(0xd4553f),
            TrayState::Attention => None,
        }
    }

    /// Short label for the status line, in the interface language.
    pub fn label(self, bit: bool) -> &'static str {
        use crate::i18n::tr;
        match self {
            TrayState::Connected => tr("Connected"),
            TrayState::Stale => tr("Usage out of date"),
            TrayState::Searching => tr("Looking for device"),
            TrayState::AuthError => tr("Signed out"),
            TrayState::Attention if bit => tr("Needs attention"),
            TrayState::Attention => tr("Claude needs you"),
        }
    }
}

/// Monochrome body colour on the tray (a light neutral that reads on both
/// dark and light panels).
pub const TRAY_MONO: u32 = 0xd8d6cf;
/// Full-colour body for attention (the device's Clawd orange).
pub const TRAY_ATTENTION: u32 = 0xde7552;

/// Rasterize a tray icon at multiples of 16 px. Clawd is point sampled,
/// Bit is painted at the native scale. Both keep the same status dot.
pub fn tray_icon_rgba(state: TrayState, size: u32, portrait: Portrait) -> Vec<u8> {
    let k = (size / 16).max(1) as usize;
    let s = 16 * k;
    let mut px = vec![0u8; s * s * 4];
    if let Portrait::Bit(_) = portrait {
        // Use the full 16 px width. The ordinary portrait slot has
        // generous side padding, which costs two pixels per side here.
        let frame = portrait.rgba(20 * k, 13 * k);
        let mut face = Vec::with_capacity(s * 13 * k * 4);
        for row in frame.chunks_exact(20 * k * 4) {
            face.extend_from_slice(&row[2 * k * 4..18 * k * 4]);
        }
        let start = k * s * 4;
        px[start..start + face.len()].copy_from_slice(&face);
    }
    let mut put = |x: usize, y: usize, rgb: u32| {
        for dy in 0..k {
            for dx in 0..k {
                let i = ((y * k + dy) * s + (x * k + dx)) * 4;
                px[i] = (rgb >> 16) as u8;
                px[i + 1] = (rgb >> 8) as u8;
                px[i + 2] = rgb as u8;
                px[i + 3] = 0xff;
            }
        }
    };
    if portrait == Portrait::Clawd {
        let body = if state == TrayState::Attention { TRAY_ATTENTION } else { TRAY_MONO };
        for y in 0..11 {
            for x in 0..16 {
                let (sc, sr) = ((x * 3) / 2, (y * 3) / 2);
                let v = idle_cell(sc, sr);
                if v == 0 {
                    continue;
                }
                put(x, y + 2, if is_eye(v) { 0x000000 } else { body });
            }
        }
    }
    if let Some(dot) = state.dot() {
        for y in 9..15 {
            for x in 10..16 {
                put(x, y, 0x000000);
            }
        }
        for y in 10..14 {
            for x in 11..15 {
                put(x, y, dot);
            }
        }
    }
    px
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn idle_body_is_the_official_frame() {
        assert_eq!((IDLE_W, IDLE_H), (24, 16));
        // Two eyes, symmetric enough to read as a face.
        let eyes: Vec<(usize, usize)> = (0..IDLE_H)
            .flat_map(|r| (0..IDLE_W).map(move |c| (c, r)))
            .filter(|&(c, r)| is_eye(idle_cell(c, r)))
            .collect();
        assert!(!eyes.is_empty(), "idle frame has eye cells");
        let filled = IDLE_CELLS.iter().filter(|&&v| v != 0).count();
        assert!(filled > 150, "body is mostly filled ({filled})");
    }

    fn pixel(img: &[u8], size: usize, x: usize, y: usize) -> [u8; 4] {
        let i = (y * size + x) * 4;
        [img[i], img[i + 1], img[i + 2], img[i + 3]]
    }

    #[test]
    fn bit_follows_account_usage_and_freshness() {
        let mut s = crate::ipc::StatusSnapshot { tray: "Connected".into(), ..Default::default() };
        assert_eq!(Portrait::for_status(&s), Portrait::Clawd);
        s.codex = true;
        s.week_pct = Some(34);
        assert_eq!(Portrait::for_status(&s), Portrait::Bit(BitPose::Idle));
        assert_eq!(Portrait::for_status(&s).at_time(1500), (Portrait::Bit(BitPose::Blink), Some(100)));
        s.polling = true;
        assert_eq!(Portrait::for_status(&s), Portrait::Bit(BitPose::Think));
        assert_eq!(Portrait::for_status(&s).at_time(400).0, Portrait::Bit(BitPose::Busy));
        assert_eq!(Portrait::for_status(&s).at_time(1100).0, Portrait::Bit(BitPose::Type));
        s.week_pct = Some(100);
        assert_eq!(Portrait::for_status(&s), Portrait::Bit(BitPose::Limit));
        s.week_pct = Some(42);
        s.session_pct = Some(100);
        assert_eq!(Portrait::for_status(&s), Portrait::Bit(BitPose::Limit));
        s.tray = "Stale".into();
        assert_eq!(Portrait::for_status(&s), Portrait::Bit(BitPose::Sleep));
        s.tray = "Attention".into();
        assert_eq!(Portrait::for_status(&s), Portrait::Bit(BitPose::Alert));
        s.codex = false;
        assert_eq!(Portrait::for_status(&s), Portrait::Clawd);
    }

    #[test]
    fn animation_wakes_only_at_a_change_and_wraps() {
        use BitPose::*;
        for fixed in [Portrait::Clawd, Portrait::Bit(Alert), Portrait::Bit(Limit)] {
            assert_eq!(fixed.at_time(10300), (fixed, None));
        }
        for (start, clip) in [(Idle, REST), (Think, WORK), (Sleep, NAP)] {
            let face = Portrait::Bit(start);
            let duration = clip.len() as u64 * 100;
            assert_eq!(face.at_time(duration).0, face);
            for t in (0..duration).step_by(37) {
                let (shown, wait) = face.at_time(t);
                let next = t + wait.unwrap();
                assert_eq!(face.at_time(next - 1).0, shown);
                assert_ne!(face.at_time(next).0, shown);
            }
        }
        for pose in [Type, Stars, Magic, RockRight, Dream, Pop, Wink] {
            assert_eq!(pose.image().dimensions(), (192, 128));
            assert_eq!(pose.image().get_pixel(0, 0).0, [0; 4]);
        }
    }

    #[test]
    fn bit_tray_preserves_badge_and_has_two_visible_eyes() {
        for size in [16, 32] {
            let img = tray_icon_rgba(TrayState::Connected, size, Portrait::Bit(BitPose::Idle));
            let k = size as usize / 16;
            assert_eq!(pixel(&img, 16 * k, 12 * k, 11 * k), [0x78, 0x8c, 0x5d, 255]);
            for x in [5, 9] {
                let dark = (6 * k..9 * k)
                    .flat_map(|y| (x * k..(x + 2) * k).map(move |x| (x, y)))
                    .filter(|&(x, y)| {
                        let [r, g, b, a] = pixel(&img, 16 * k, x, y);
                        r < 100 && g < 90 && b < 160 && a > 240
                    })
                    .count();
                assert!(dark >= k, "missing eye near {x} on {size} px icon");
            }
        }
        let face = Portrait::Bit(BitPose::Idle).rgba(96, 64);
        assert_eq!(pixel(&face, 96, 0, 0), [0; 4]);
        let [r, g, b, a] = pixel(&face, 96, 48, 30);
        assert!(b > r && r > g && a == 255, "violet body");
    }

    #[test]
    fn eyes_survive_at_16px() {
        let img = tray_icon_rgba(TrayState::Connected, 16, Portrait::Clawd);
        assert_eq!(img.len(), 16 * 16 * 4);
        // Black opaque pixels inside the body area (excluding the dot ring).
        let dark = (0..16)
            .flat_map(|y| (0..16).map(move |x| (x, y)))
            .filter(|&(x, y)| !(x >= 10 && y >= 9))
            .filter(|&(x, y)| pixel(&img, 16, x, y) == [0, 0, 0, 255])
            .count();
        assert!(dark >= 2, "two dark eye pixels, found {dark}");
    }

    #[test]
    fn dot_colours_and_attention() {
        let img = tray_icon_rgba(TrayState::Stale, 32, Portrait::Clawd);
        assert_eq!(pixel(&img, 32, 24, 22), [0xd4, 0xa2, 0x4c, 255]);
        let att = tray_icon_rgba(TrayState::Attention, 16, Portrait::Clawd);
        let orange = att.chunks(4).filter(|p| p == &[0xde, 0x75, 0x52, 255]).count();
        assert!(orange > 60, "attention is full colour");
        assert!(TrayState::Attention.dot().is_none());
        assert!(!att.chunks(4).any(|p| p == [0x78, 0x8c, 0x5d, 255]), "no state dot on attention");
    }
}
