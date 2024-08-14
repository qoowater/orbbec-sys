#include <stdlib.h>
#include "depth_camera.hpp"
#include "wrap_depth_camera.hpp"

struct depth_camera
{
    void *obj;
};

depth_camera_t *camera_create()
{
    depth_camera_t *m;
    DepthCamera *obj;

    m = (typeof(m))malloc(sizeof(*m));
    obj = new DepthCamera();
    m->obj = obj;

    return m;
}

void camera_destroy(depth_camera_t *c)
{
    if (c == NULL)
        return;
    delete static_cast<DepthCamera *>(c->obj);
    free(c);
}

int camera_get_pcl(depth_camera_t *m, s_pcl_frame *frame)
{
    // printf(">>camera_get_pcl \n");
    DepthCamera *obj;
    frame->len = 0;
    if (m == NULL)
        return -1;

    obj = static_cast<DepthCamera *>(m->obj);
    std::vector<s_pcl_mm> data = obj->get_pcl();

    frame->len = data.size();
    std::copy(data.begin(), data.end(), frame->payload);
    // printf("<< camera_get_pcl %d\n", frame->len);
    return data.size();
}
s_pcl_frame *frame_buf_create(int size)
{
    s_pcl_frame *f = (s_pcl_frame *)malloc(sizeof(*f) + sizeof(s_pcl_mm) * size);
    f->max_len = size;
    return f;
}

int frame_buf_free(s_pcl_frame *f)
{
    if (f == NULL)
        return -1;
    free(f);
    return 1;
}