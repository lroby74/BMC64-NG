

#include "pi3kms/pi3_kms_dlist.h"

#include <string.h>

namespace pi3kms {

namespace {

const uint32_t kCtl0End = 1U << 31U;
const uint32_t kCtl0Valid = 1U << 30U;
const uint32_t kCtl0SizeShift = 24U;
const uint32_t kCtl0SizeMask = 0x3fU;
const uint32_t kCtl0OrderShift = 13U;
const uint32_t kOrderXrgb = 2U;
const uint32_t kOrderAbgr = 3U;
const uint32_t kCtl0RgbaExpandRound = 3U << 11U;
const uint32_t kCtl0Scl1Shift = 8U;
const uint32_t kCtl0Scl0Shift = 5U;
const uint32_t kCtl0Unity = 1U << 4U;
const uint32_t kPixelFormatRgb565 = 4U;
const uint32_t kPixelFormatRgba8888 = 7U;
const uint32_t kPos0FixedAlphaOpaque = 0xffU << 24U;
const uint32_t kPos0YShift = 12U;
const uint32_t kPos2AlphaModeFixed = 1U << 30U;
const uint32_t kContext = 0xc0c0c0c0U;
const uint32_t kMaximumCoordinate = 0x0fffU;
const uint32_t kMaximumDimension = 0x0fffU;
const uint32_t kMaximumPitch = 0xffffU;
const uint32_t kPpfNoInterpolation = 1U << 31U;
const uint32_t kPpfAgc = 1U << 30U;
const uint32_t kPpfPhaseBits = 6U;
const uint32_t kLbmWords = 48U * 1024U;

enum Scaling {
  kScalingNone = 0,
  kScalingPpf,
  kScalingTpz
};

constexpr uint32_t PpfFilterWord(int c0, int c1, int c2) {
  return (static_cast<uint32_t>(c0 & 0x1ff) << 0U) |
         (static_cast<uint32_t>(c1 & 0x1ff) << 9U) |
         (static_cast<uint32_t>(c2 & 0x1ff) << 18U);
}


const uint32_t kNearestKernelUnique[6] = {
  PpfFilterWord(0, 0, 0), PpfFilterWord(0, 0, 0), PpfFilterWord(1, 1, 1),
  PpfFilterWord(1, 255, 255), PpfFilterWord(255, 255, 255), PpfFilterWord(255, 255, 0)
};
const uint32_t kMitchellKernelUnique[6] = {
  PpfFilterWord(0, -2, -6), PpfFilterWord(-8, -10, -8), PpfFilterWord(-3, 2, 18),
  PpfFilterWord(50, 82, 119), PpfFilterWord(155, 187, 213), PpfFilterWord(227, 227, 0)
};
const uint32_t kLowKernelUnique[6] = {
  PpfFilterWord(0, 0, 0), PpfFilterWord(0, 0, 0), PpfFilterWord(0, 0, 1),
  PpfFilterWord(1, 32, 96), PpfFilterWord(160, 224, 255), PpfFilterWord(255, 255, 0)
};

bool FitsDisplay(uint32_t start, uint32_t size, uint32_t display_size) {
  return start <= display_size && size <= display_size - start;
}


Scaling GetScaling(uint32_t source, uint32_t destination) {
  if (source == destination) {
    return kScalingNone;
  }
  if (source <= 1U) {
    return kScalingTpz;
  }
  return 3U * destination >= 2U * source ? kScalingPpf : kScalingTpz;
}


uint32_t ScaleField(Scaling horizontal, Scaling vertical) {
  const uint32_t key = (static_cast<uint32_t>(horizontal) << 2U) | static_cast<uint32_t>(vertical);
  switch (key) {
    case (kScalingPpf << 2U) | kScalingPpf: return 0U;
    case (kScalingTpz << 2U) | kScalingPpf: return 1U;
    case (kScalingPpf << 2U) | kScalingTpz: return 2U;
    case (kScalingTpz << 2U) | kScalingTpz: return 3U;
    case (kScalingPpf << 2U) | kScalingNone: return 4U;
    case (kScalingNone << 2U) | kScalingPpf: return 5U;
    case (kScalingNone << 2U) | kScalingTpz: return 6U;
    case (kScalingTpz << 2U) | kScalingNone: return 7U;
    default: return 0U;
  }
}


uint32_t PpfWord(uint32_t source, uint32_t destination, bool nearest) {
  const uint32_t source_fixed = source << 16U;
  uint32_t scale = source_fixed / destination;
  int32_t phase = -(1 << (kPpfPhaseBits - 1U));
  scale &= ~1U;
  const int32_t precision_error =
      static_cast<int32_t>(source_fixed - destination * scale) >> (16U - kPpfPhaseBits);
  phase += precision_error >> 1U;
  if (phase >= (1 << kPpfPhaseBits)) {
    phase = (1 << kPpfPhaseBits) - 1;
  }
  phase &= 0x7f;
  return (nearest ? kPpfNoInterpolation : 0U) | kPpfAgc | ((scale & 0x1ffffU) << 8U) |
         static_cast<uint32_t>(phase);
}


uint32_t TpzWord0(uint32_t source, uint32_t destination) {
  const uint32_t source_fixed = source << 16U;
  const uint32_t scale = (destination << 16U) < source_fixed ? source_fixed / destination : (1U << 16U) + 1U;
  return (scale & 0x1fffffU) << 8U;
}

uint32_t TpzWord1(uint32_t source, uint32_t destination) {
  const uint32_t source_fixed = source << 16U;
  if ((destination << 16U) < source_fixed) {
    const uint32_t scale = source_fixed / destination;
    return (~0U / scale) & 0xffffU;
  }
  return (1U << 16U) - 1U;
}

bool Append(uint32_t value, uint32_t *words, uint32_t capacity, uint32_t *count) {
  if (*count >= capacity) {
    return false;
  }
  words[(*count)++] = value;
  return true;
}

bool PlaneOk(const Hvs4Plane &plane, uint32_t display_width, uint32_t display_height) {
  const uint32_t bytes_per_pixel = plane.format == kHvs4PixelFormatArgb8888 ? 4U : 2U;
  return plane.framebuffer_bus_address != 0U && (plane.framebuffer_bus_address & 3U) == 0U &&
         plane.width != 0U && plane.width <= kMaximumDimension &&
         plane.height != 0U && plane.height <= kMaximumDimension &&
         plane.destination_x <= kMaximumCoordinate && plane.destination_y <= kMaximumCoordinate &&
         plane.destination_width != 0U && plane.destination_width <= kMaximumDimension &&
         plane.destination_height != 0U && plane.destination_height <= kMaximumDimension &&
         display_width != 0U && display_width <= kMaximumDimension &&
         display_height != 0U && display_height <= kMaximumDimension &&
         FitsDisplay(plane.destination_x, plane.destination_width, display_width) &&
         FitsDisplay(plane.destination_y, plane.destination_height, display_height) &&
         plane.pitch >= plane.width * bytes_per_pixel && plane.pitch <= kMaximumPitch &&
         (plane.pitch & (bytes_per_pixel - 1U)) == 0U &&
         (plane.format == kHvs4PixelFormatRgb565 || plane.format == kHvs4PixelFormatArgb8888) &&
         (plane.filter == kHvs4ScaleFilterNearest || plane.filter == kHvs4ScaleFilterMitchell ||
          plane.filter == kHvs4ScaleFilterLow);
}

bool AppendPlane(const Hvs4Plane &plane, uint32_t plane_index, uint32_t display_width,
                 uint32_t display_height, uint32_t *words, uint32_t capacity, uint32_t *count,
                 Hvs4FilterKernelUsage *required_kernels) {
  if (!PlaneOk(plane, display_width, display_height)) {
    return false;
  }
  const Scaling horizontal = GetScaling(plane.width, plane.destination_width);
  const Scaling vertical = GetScaling(plane.height, plane.destination_height);
  const bool unity = horizontal == kScalingNone && vertical == kScalingNone;
  const bool nearest = plane.filter == kHvs4ScaleFilterNearest;
  const bool low = plane.filter == kHvs4ScaleFilterLow;
  const bool argb = plane.format == kHvs4PixelFormatArgb8888;
  const uint32_t lbm = Hvs4LbmWords(plane);
  if (lbm > kHvs4LbmPlaneStrideWords || (plane_index + 1U) * kHvs4LbmPlaneStrideWords > kLbmWords) {
    return false;
  }
  const uint32_t start = *count;
  if (!Append(0U, words, capacity, count) ||
      !Append(kPos0FixedAlphaOpaque | (plane.destination_y << kPos0YShift) | plane.destination_x,
              words, capacity, count)) {
    return false;
  }
  if (!unity && !Append((plane.destination_height << 16U) | plane.destination_width, words, capacity, count)) {
    return false;
  }
  if (!Append((argb ? 0U : kPos2AlphaModeFixed) | (plane.height << 16U) | plane.width, words, capacity, count) ||
      !Append(kContext, words, capacity, count) ||
      !Append(plane.framebuffer_bus_address, words, capacity, count) ||
      !Append(kContext, words, capacity, count) ||
      !Append(plane.pitch & kMaximumPitch, words, capacity, count)) {
    return false;
  }
  if (vertical != kScalingNone &&
      !Append(plane_index * kHvs4LbmPlaneStrideWords, words, capacity, count)) {
    return false;
  }
  if (horizontal == kScalingPpf &&
      !Append(PpfWord(plane.width, plane.destination_width, nearest), words, capacity, count)) {
    return false;
  }
  if (vertical == kScalingPpf &&
      (!Append(PpfWord(plane.height, plane.destination_height, nearest), words, capacity, count) ||
       !Append(kContext, words, capacity, count))) {
    return false;
  }
  if (horizontal == kScalingTpz &&
      (!Append(TpzWord0(plane.width, plane.destination_width), words, capacity, count) ||
       !Append(TpzWord1(plane.width, plane.destination_width), words, capacity, count))) {
    return false;
  }
  if (vertical == kScalingTpz &&
      (!Append(TpzWord0(plane.height, plane.destination_height), words, capacity, count) ||
       !Append(TpzWord1(plane.height, plane.destination_height), words, capacity, count) ||
       !Append(kContext, words, capacity, count))) {
    return false;
  }
  if (horizontal == kScalingPpf || vertical == kScalingPpf) {
    const uint32_t kernel = nearest ? kHvs4NearestKernelSlot : low ? kHvs4LowKernelSlot : kHvs4MitchellKernelSlot;
    for (uint32_t i = 0U; i < 4U; ++i) {
      if (!Append(kernel, words, capacity, count)) {
        return false;
      }
    }
    if (nearest) {
      required_kernels->nearest = true;
    } else if (low) {
      required_kernels->low = true;
    } else {
      required_kernels->mitchell = true;
    }
  }
  const uint32_t plane_words = *count - start;
  if (plane_words == 0U || plane_words > kCtl0SizeMask) {
    return false;
  }
  const uint32_t scl = unity ? 0U : ScaleField(horizontal, vertical);
  words[start] = kCtl0Valid | (plane_words << kCtl0SizeShift) |
                 ((argb ? kOrderAbgr : kOrderXrgb) << kCtl0OrderShift) | kCtl0RgbaExpandRound |
                 (scl << kCtl0Scl1Shift) | (scl << kCtl0Scl0Shift) | (unity ? kCtl0Unity : 0U) |
                 (argb ? kPixelFormatRgba8888 : kPixelFormatRgb565);
  return true;
}

void BuildKernel(const uint32_t unique[6], uint32_t words[kHvs4FilterKernelWords]) {
  for (uint32_t i = 0U; i < kHvs4FilterKernelWords; ++i) {
    words[i] = unique[i < 6U ? i : kHvs4FilterKernelWords - i - 1U];
  }
}

}

uint32_t Hvs4LbmWords(const Hvs4Plane &plane) {
  const Scaling horizontal = GetScaling(plane.width, plane.destination_width);
  const Scaling vertical = GetScaling(plane.height, plane.destination_height);
  if (vertical == kScalingNone) {
    return 0U;
  }
  const uint32_t pix_per_line = horizontal == kScalingTpz ? plane.destination_width : plane.width;
  uint32_t lbm = pix_per_line * (vertical == kScalingTpz ? 8U : 16U);
  lbm = (lbm + 63U) / 64U * 64U;
  return lbm / 2U;
}

bool InspectHvs4Dlist(const uint32_t *words, uint32_t word_count, Hvs4DlistInfo *info) {
  if (info == nullptr) {
    return false;
  }
  memset(info, 0, sizeof *info);
  if (words == nullptr || word_count == 0U) {
    return false;
  }
  uint32_t offset = 0U;
  while (offset < word_count) {
    const uint32_t control = words[offset];
    if ((control & kCtl0End) != 0U) {
      info->end_found = true;
      info->used_words = offset + 1U;
      return true;
    }
    if ((control & kCtl0Valid) == 0U) {
      return false;
    }
    const uint32_t plane_words = (control >> kCtl0SizeShift) & kCtl0SizeMask;
    if (plane_words == 0U || plane_words >= word_count - offset) {
      return false;
    }
    offset += plane_words;
    ++info->plane_count;
  }
  return false;
}


bool Hvs4ControlOrEndWord(const uint32_t *words, uint32_t word_count, uint32_t index) {
  if (words == nullptr || word_count == 0U) {
    return false;
  }
  if (index == word_count - 1U) {
    return true;
  }
  uint32_t offset = 0U;
  while (offset < word_count - 1U) {
    if (index == offset) {
      return true;
    }
    const uint32_t plane_words = (words[offset] >> kCtl0SizeShift) & kCtl0SizeMask;
    if (plane_words == 0U || plane_words >= word_count - offset) {
      return false;
    }
    offset += plane_words;
  }
  return false;
}

bool BuildHvs4Dlist(const Hvs4Plane *planes, uint32_t plane_count, uint32_t display_width,
                    uint32_t display_height, uint32_t *words, uint32_t capacity, uint32_t *word_count,
                    Hvs4FilterKernelUsage *required_kernels) {
  if (word_count != nullptr) {
    *word_count = 0U;
  }
  if (required_kernels != nullptr) {
    memset(required_kernels, 0, sizeof *required_kernels);
  }
  if (planes == nullptr || plane_count == 0U || plane_count > kHvs4MaximumPlanes || words == nullptr ||
      word_count == nullptr || required_kernels == nullptr || capacity == 0U ||
      capacity > kHvs4MaximumArmDlistWords) {
    return false;
  }
  uint32_t count = 0U;
  for (uint32_t i = 0U; i < plane_count; ++i) {
    if (!AppendPlane(planes[i], i, display_width, display_height, words, capacity, &count, required_kernels)) {
      return false;
    }
  }
  if (!Append(kCtl0End, words, capacity, &count)) {
    return false;
  }
  *word_count = count;
  return true;
}

void BuildHvs4NearestKernel(uint32_t words[kHvs4FilterKernelWords]) { BuildKernel(kNearestKernelUnique, words); }
void BuildHvs4MitchellKernel(uint32_t words[kHvs4FilterKernelWords]) { BuildKernel(kMitchellKernelUnique, words); }
void BuildHvs4LowKernel(uint32_t words[kHvs4FilterKernelWords]) { BuildKernel(kLowKernelUnique, words); }

}
