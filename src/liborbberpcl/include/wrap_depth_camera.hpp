#pragma once
#include <stdint.h>
#include <time.h>
#include <cstddef>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef struct
    {
        int16_t x;
        int16_t y;
        int16_t z;
    } s_pcl_mm;

    typedef struct
    {
        uint64_t timestamp;
        unsigned seq;
        size_t len;
        size_t max_len;
        s_pcl_mm payload[0];
    } s_pcl_frame;

    struct depth_camera;
    typedef struct depth_camera depth_camera_t;

    depth_camera_t *camera_create();
    void camera_destroy(depth_camera_t *c);

    int camera_get_pcl(depth_camera_t *c, s_pcl_frame *frame);
    s_pcl_frame *frame_buf_create(int size);
    int frame_buf_free(s_pcl_frame *f);

#ifdef __cplusplus
}
#endif
