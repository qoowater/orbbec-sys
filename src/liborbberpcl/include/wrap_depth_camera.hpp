#pragma once
#include <stdint.h>
#include <time.h>
#include <cstddef>
typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} s_pcl_mm;

struct PCLFrame
{
    time_t timestamp;
    unsigned seq;
    size_t len;
    s_pcl_mm payload[0];
};

#ifdef __cplusplus
extern "C"
{
#endif

    struct depth_camera;
    typedef struct depth_camera depth_camera_t;

    depth_camera_t *camera_create();
    void camera_destroy(depth_camera_t *c);

    PCLFrame camera_get_pcl(depth_camera_t *c);

#ifdef __cplusplus
}
#endif
