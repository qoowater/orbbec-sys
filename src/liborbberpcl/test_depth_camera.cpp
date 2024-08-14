#include "wrap_depth_camera.hpp"
#include <unistd.h>
#include <stdio.h>
int main()
{
    depth_camera_t *camera = camera_create();
    s_pcl_frame *frame = frame_buf_create(640 * 480);
    int total = 0;
    while (true)
    {
        int count = camera_get_pcl(camera, frame);
        usleep(100 * 1000);
        printf("[%d] get pcl %d\n", total++, count);
    }
}