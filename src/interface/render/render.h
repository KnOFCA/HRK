#pragma once
#include "kernel/base/base.h"
namespace hrk {
using TextureHandle = uint32_t;
struct Color {
  float r, g, b, a;
};
struct SpriteDrawCommand {
  Vec2 position;
  Vec2 size;
  Color color;
  TextureHandle texture = 0;
};
struct Vertex {
  float x, y, depth;
  Color color;
};
constexpr size_t vertexLimit = 1024;
struct Segment {
  EntityId id;
  TimeNs start, end;
};
inline bool validBatch(const Vertex *v, size_t n) {
  if (!v || !n || n > vertexLimit || n % 3)
    return false;
  auto unit = [](float x) { return x >= 0 && x <= 1; };
  for (size_t i = 0; i < n; ++i) {
    const auto &p = v[i];
    auto c = p.color;
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !unit(p.depth) ||
        !unit(c.r) || !unit(c.g) || !unit(c.b) || !unit(c.a))
      return false;
  }
  return true;
}
class IRenderContext {
public:
  virtual bool supportsTriangles() const { return false; }
  virtual bool triangles(const Vertex *, size_t) { return false; }
  virtual void segments(const Segment *, size_t) {}
  virtual ~IRenderContext() = default;
  virtual void clear(Color color) = 0;
  virtual void sprite(const SpriteDrawCommand &command) = 0;
};
} // namespace hrk
