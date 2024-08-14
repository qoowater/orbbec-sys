#pragma once
#include "wrap_depth_camera.hpp"
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>

class DepthCamera
{
public:
  DepthCamera();
  int read_pcl(s_pcl_frame *frame);

private:
  class Impl;
  std::shared_ptr<Impl> impl;
};
std::unique_ptr<DepthCamera> new_depth_camera();