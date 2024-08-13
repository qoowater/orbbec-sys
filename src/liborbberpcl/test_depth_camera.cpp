#include "depth_camera.hpp"
#include "export_camera.hpp"

int main()
{
    std::unique_ptr<DepthCamera> camera = new_depth_camera();
    return 1;
}