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

PCLFrame camera_get_pcl(depth_camera_t *m)
{
    DepthCamera *obj;
    PCLFrame frame;
    frame.len = 0;
    if (m == NULL)
        return frame;

    obj = static_cast<DepthCamera *>(m->obj);
    std::vector<s_pcl_mm> data = obj->get_pcl();
    frame.len = data.size();
    return frame;
}
