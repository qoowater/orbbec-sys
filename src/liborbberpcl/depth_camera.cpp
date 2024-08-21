#include "depth_camera.hpp"
#include "libobsensor/ObSensor.hpp"
#include "tictoc.h"
#include <sstream>
// #include <spdlog/spdlog.h>
// #include <spdlog/sinks/dist_sink.h>
// #include <spdlog/sinks/rotating_file_sink.h>
// #include <spdlog/sinks/stdout_sinks.h>

#define ENABLE_CALLBACK
#define CAMERA_WIDTH 320
#define FRAME_RATE 15
#define MAX_SIZE (640 * 480)
class DepthCamera::Impl
{
  friend DepthCamera;

public:
  Impl(void)
  {
    m_pcl_read.reserve(MAX_SIZE);
    m_pcl_write.reserve(MAX_SIZE);
    init();
    turn_on();
  };
  virtual ~Impl(void)
  {
    turn_off();
    m_run = false;
    m_cond_var.notify_all();
    if (m_thread != nullptr)
    {
      if (m_thread->joinable())
      {
        m_thread->join();
      }
      m_thread = nullptr;
    }
  };
  void turn_on(void);
  void turn_off(void);
  void set_debug(const bool is_debug, const std::string path)
  {
    m_debug = is_debug;
    m_path = path;
  }
  std::vector<s_pcl_mm> get_pcl(void) { return m_pcl; }
  // void initialization(void) override;

protected:
  void to_point_cloud(std::shared_ptr<ob::Frame> frame);

private:
  void init(void);
  void run(void);

  std::unique_ptr<std::thread> m_thread{nullptr};
  // Configure which streams to enable or disable for the Pipeline by creating a
  // Config
  std::shared_ptr<ob::Config> config;
  ob::Pipeline pipeline;

  std::string m_path;
  bool m_debug{false};
  bool m_run{false};
  std::mutex m_mutex;
  std::mutex m_mutex_thread;
  std::queue<std::shared_ptr<ob::FrameSet>> m_queue;
  std::condition_variable m_cond_var;
  std::vector<s_pcl_mm> m_pcl;

  uint16_t m_width{0};
  uint16_t m_height{0};

protected:
  std::mutex m_mutex_swap_buf;
  uint32_t m_pcl_num{0};
  uint16_t m_count{0};
  uint64_t m_pcl_time{0};
  std::vector<s_pcl_mm> m_pcl_read;
  std::vector<s_pcl_mm> m_pcl_write;
};

DepthCamera::DepthCamera() : impl(new class DepthCamera::Impl) {}
int DepthCamera::read_pcl(s_pcl_frame *frame)
{
  {
    std::lock_guard<std::mutex> lock{impl->m_mutex_swap_buf};
    if (impl->m_pcl_num > 0)
    {
      std::copy(impl->m_pcl_read.begin(), impl->m_pcl_read.begin() + impl->m_pcl_num, frame->payload);
    }
    frame->len = impl->m_pcl_num;
    frame->seq = impl->m_count;
    frame->timestamp = impl->m_pcl_time;
    return impl->m_pcl_num;
  }
}
void DepthCamera::Impl::to_point_cloud(std::shared_ptr<ob::Frame> frame)
{
  int pointsSize = frame->dataSize() / sizeof(OBPoint);
  if (pointsSize > MAX_SIZE)
  {
    std::cout << "buf can't fit" << std::endl;
    return;
  }
  OBPoint *point = (OBPoint *)frame->data();
  const int64_t pcl_time =
      std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::system_clock::now().time_since_epoch())
          .count();

  s_pcl_mm p;
  uint32_t pcl_num = 0;
  for (int i = 0; i < pointsSize; i++)
  {
    if (point->z < 1 && point->x < 1 && point->y < 1)
    {
      point++;
      continue;
    }

    p.x = (int16_t)point->z;
    p.y = (int16_t)point->x * -1;
    p.z = (int16_t)point->y * -1;

    m_pcl_write[pcl_num++] = p;
    point++;
  }

  {
    std::lock_guard<std::mutex> lock{m_mutex_swap_buf};
    m_pcl_write.swap(m_pcl_read);
    m_pcl_num = pcl_num;
    m_pcl_time = (uint64_t)pcl_time;
  }

  // std::cout
  //     << "to_point_cloud " << pcl_num << "/" << pointsSize << std::endl;
}

void DepthCamera::Impl::init(void)
{
  std::cout << ">>init" << std::endl;
  //  ob::Context::setLoggerSeverity(OB_LOG_SEVERITY_WARN);
  config = std::make_shared<ob::Config>();
  auto profiles = pipeline.getStreamProfileList(OB_SENSOR_DEPTH);
  std::shared_ptr<ob::VideoStreamProfile> depthProfile = nullptr;
  depthProfile = profiles->getVideoStreamProfile(CAMERA_WIDTH, OB_HEIGHT_ANY,
                                                 OB_FORMAT_ANY, FRAME_RATE);
  if (depthProfile != nullptr)
  {
    config->enableStream(depthProfile);
  }
  std::cout << "<<init" << std::endl;
}

void DepthCamera::Impl::turn_on(void)
{
  std::cout << ">>turn_on" << std::endl;
#ifdef ENABLE_CALLBACK
  ob::FrameSetCallback callback = [&](std::shared_ptr<ob::FrameSet> frameSet)
  {
    std::lock_guard<std::mutex> lock{this->m_mutex};
    if (this->m_queue.size() > FRAME_RATE)
    {
      this->m_queue.pop();
    }
    this->m_queue.push(frameSet);
    this->m_cond_var.notify_one();
  };
  pipeline.start(config, callback);
#else
  pipeline.start(config);
#endif
  m_run = true;
  m_thread = std::make_unique<std::thread>(
      &DepthCamera::Impl::run, this);
  // m_thread->set_name("OrbbecDabai");
  std::cout << "<<turn_on" << std::endl;
}

void DepthCamera::Impl::turn_off(void)
{
  std::cout << ">>turn_off" << std::endl;
  //  stop the pipeline
  pipeline.stop();

  m_run = false;
  if (m_thread != nullptr)
  {
    if (m_thread->joinable())
    {
      m_thread->join();
    }
    m_thread = nullptr;
  }
  std::cout << "<<turn_off" << std::endl;
}

void DepthCamera::Impl::run(void)
{
  // Create a point cloud Filter object (the device parameters will be obtained
  // inside the Pipeline when the point cloud filter is created, so try to
  // configure the device before creating the filter)
  ob::PointCloudFilter pointCloud;
  // get camera intrinsic and extrinsic parameters form pipeline and set to
  // point cloud filter
  auto cameraParam = pipeline.getCameraParam();
  pointCloud.setCameraParam(cameraParam);
  pointCloud.setCreatePointFormat(OB_FORMAT_POINT);

  TicToc clock;
  while (m_run)
  {
    std::shared_ptr<ob::FrameSet> frame_set = nullptr;
#ifdef ENABLE_CALLBACK
    std::unique_lock<std::mutex> lock(m_mutex_thread);
    if (m_queue.empty())
    {
      m_cond_var.wait(lock);
    }
    {
      std::lock_guard<std::mutex> lock{this->m_mutex};
      frame_set = m_queue.front();
      m_queue.pop();
    }
#else
    frame_set = pipeline.waitForFrames(100);
#endif
    if (frame_set != nullptr)
    {
      auto depth_frame = frame_set->depthFrame();
      if (depth_frame != nullptr)
      {
        m_count++;
        m_width = depth_frame->width();
        m_height = depth_frame->height();
        pointCloud.setPositionDataScaled(depth_frame->getValueScale());
        std::shared_ptr<ob::Frame> frame = pointCloud.process(frame_set);
        to_point_cloud(frame);
      }
    }
    const double duration_ms = clock.toc();
    if (duration_ms > 3000)
    {
      std::cout << "depth_frame: " << m_width << "x" << m_height << ", "
                << m_count / duration_ms * 1000.0 << ", queue " << m_queue.size() << std::endl;
      m_count = 1;
      clock.tic();
    }
  }
}

std::unique_ptr<DepthCamera> new_depth_camera()
{
  return std::make_unique<DepthCamera>();
}
