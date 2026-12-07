#ifndef PI3KMS_PI3_KMS_DLIST_H
#define PI3KMS_PI3_KMS_DLIST_H















#include <stdint.h>

namespace pi3kms {

static const uint32_t kHvs4DlistWordCapacity = 4096U;
static const uint32_t kHvs4MaximumPlanes = 4U;
static const uint32_t kHvs4MaximumArmDlistWords = 96U;
static const uint32_t kHvs4MitchellKernelSlot = 3024U;
static const uint32_t kHvs4NearestKernelSlot = 3040U;
static const uint32_t kHvs4LowKernelSlot = 3056U;
static const uint32_t kHvs4FilterKernelWords = 11U;
static const uint32_t kHvs4ArmDlistSlots[2] = {3072U, 3168U};
static const uint32_t kHvs4LbmPlaneStrideWords = 12288U;

enum Hvs4PixelFormat {
  kHvs4PixelFormatRgb565 = 0,
  kHvs4PixelFormatArgb8888
};

enum Hvs4ScaleFilter {
  kHvs4ScaleFilterNearest = 0,
  kHvs4ScaleFilterMitchell,
  kHvs4ScaleFilterLow
};

struct Hvs4Plane {
  uint32_t framebuffer_bus_address;
  uint32_t pitch;
  uint32_t width;
  uint32_t height;
  Hvs4PixelFormat format;
  Hvs4ScaleFilter filter;
  uint32_t destination_x;
  uint32_t destination_y;
  uint32_t destination_width;
  uint32_t destination_height;
};

struct Hvs4FilterKernelUsage {
  bool nearest;
  bool mitchell;
  bool low;
};

struct Hvs4DlistInfo {
  bool end_found;
  uint32_t plane_count;
  uint32_t used_words;
};


bool InspectHvs4Dlist(const uint32_t *words, uint32_t word_count, Hvs4DlistInfo *info);




bool Hvs4ControlOrEndWord(const uint32_t *words, uint32_t word_count, uint32_t index);


bool BuildHvs4Dlist(const Hvs4Plane *planes, uint32_t plane_count,
                    uint32_t display_width, uint32_t display_height,
                    uint32_t *words, uint32_t capacity, uint32_t *word_count,
                    Hvs4FilterKernelUsage *required_kernels);


uint32_t Hvs4LbmWords(const Hvs4Plane &plane);


void BuildHvs4NearestKernel(uint32_t words[kHvs4FilterKernelWords]);
void BuildHvs4MitchellKernel(uint32_t words[kHvs4FilterKernelWords]);
void BuildHvs4LowKernel(uint32_t words[kHvs4FilterKernelWords]);

}

#endif
