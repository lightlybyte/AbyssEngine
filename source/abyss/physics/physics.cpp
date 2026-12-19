// ---------------------------------------------------------------------------
// abyss/physics/physics.cpp — High-performance rigid body physics
// ---------------------------------------------------------------------------

#include <abyss/physics/physics.h>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <unordered_set>

namespace abyss::physics {

// ===========================================================================
// World
// ===========================================================================

World::World(const WorldConfig& config)
    : m_config(config), m_nextId(0) {
    m_grid.resize(4096);
}

World::~World() = default;

u32 World::addBody(const Body& body) {
    u32 id = m_nextId++;
    Body b = body;
    b.id = id;
    if (b.mass > 0.0f) {
        b.invMass = 1.0f / b.mass;
    } else {
        b.invMass = 0.0f;
    }
    m_bodies.push_back(b);
    return id;
}

void World::removeBody(u32 id) {
    for (auto it = m_bodies.begin(); it != m_bodies.end(); ++it) {
        if (it->id == id) {
            *it = m_bodies.back();
            m_bodies.pop_back();
            return;
        }
    }
}

Body* World::getBody(u32 id) {
    for (auto& b : m_bodies) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

const Body* World::getBody(u32 id) const {
    for (const auto& b : m_bodies) {
        if (b.id == id) return &b;
    }
    return nullptr;
}

u32 World::bodyCount() const {
    return (u32)m_bodies.size();
}

void World::setGravity(const Vec3& g) {
    m_config.gravity = g;
}

void World::step(f32 dt) {
    dt = glm::clamp(dt, 0.0f, 0.25f);

    f32 remaining = dt;
    i32 subSteps = 0;
    while (remaining > 1e-4f && subSteps < m_config.maxSubSteps) {
        f32 h = glm::min(remaining, m_config.fixedDt);
        integrate(h);
        broadPhase();
        narrowPhase();
        if (m_config.enableCCD) speculativeCCD(h);
        resolveContacts(h, m_config.solverIterations);
        updateSleeping(h);
        remaining -= h;
        ++subSteps;
    }
}

void World::integrate(f32 dt) {
    for (auto& b : m_bodies) {
        if (!b.active || b.asleep || b.kinematic) continue;

        b.linearVelocity += m_config.gravity * dt;
        b.linearVelocity += b.forceAccum * b.invMass * dt;
        b.angularVelocity += b.invInertia * b.torqueAccum * dt;

        b.linearVelocity  *= b.linearDamping;
        b.angularVelocity *= b.angularDamping;

        b.forceAccum = {0, 0, 0};
        b.torqueAccum = {0, 0, 0};

        b.position += b.linearVelocity * dt;

        Quat dq = b.angularVelocity * dt;
        b.rotation = b.rotation * Quat(dq.x, dq.y, dq.z, 0.0f) * 0.5f + b.rotation;
        b.rotation = glm::normalize(b.rotation);

        Mat3 rotMat = glm::mat3_cast(b.rotation);
        Mat3 localInvInertia = Mat3(1.0f) / (b.mass * 0.166f);
        b.invInertia = rotMat * localInvInertia * glm::transpose(rotMat);

        b.sleepEnergy = glm::dot(b.linearVelocity, b.linearVelocity) +
                        glm::dot(b.angularVelocity, b.angularVelocity);
    }
}

// ---- Broad phase — uniform spatial hash ----

void World::broadPhase() {
    for (auto& cell : m_grid) cell.bodies.clear();

    for (auto& b : m_bodies) {
        if (!b.active) continue;

        // Determine which bodies are asleep/kinematic for later narrowphase checks
        bool asleep = b.asleep;
        bool kinematic = b.kinematic;

        Vec3 minB = b.position;
        Vec3 maxB = b.position;
        if (b.shape.type == ShapeType::Box) {
            minB -= b.shape.halfExtents;
            maxB += b.shape.halfExtents;
        } else if (b.shape.type == ShapeType::Sphere) {
            minB -= Vec3(b.shape.radius);
            maxB += Vec3(b.shape.radius);
        }

        // Assign body to all grid cells the AABB overlaps with
        i32 cxMin = (i32)glm::floor(minB.x / m_cellSize);
        i32 cxMax = (i32)glm::floor(maxB.x / m_cellSize);
        i32 cyMin = (i32)glm::floor(minB.y / m_cellSize);
        i32 cyMax = (i32)glm::floor(maxB.y / m_cellSize);
        i32 czMin = (i32)glm::floor(minB.z / m_cellSize);
        i32 czMax = (i32)glm::floor(maxB.z / m_cellSize);

        // Clamp to grid bounds
        cxMin = glm::max(cxMin, (i32)0);
        cxMax = glm::min(cxMax, (i32)(i32)m_grid.size() - 1);
        cyMin = glm::max(cyMin, (i32)0);
        cyMax = glm::min(cyMax, (i32)(i32)m_grid.size() - 1);
        czMin = glm::max(czMin, (i32)0);
        czMax = glm::min(czMax, (i32)(i32)m_grid.size() - 1);

        for (i32 cx = cxMin; cx <= cxMax; ++cx) {
            for (i32 cy = cyMin; cy <= cyMax; ++cy) {
                for (i32 cz = czMin; cz <= czMax; ++cz) {
                    u32 h = ((u32)cx * 73856093u) ^
                            ((u32)cy * 19349663u) ^
                            ((u32)cz * 83492791u);
                    u32 idx = h % (u32)m_grid.size();
                    m_grid[idx].bodies.push_back(b.id);
                }
            }
        }
    }
}

// ---- Narrow phase ----

static bool testSphereSphere(const Body& a, const Body& b, Contact& c) {
    Vec3 delta = b.position - a.position;
    f32 distSq = glm::dot(delta, delta);
    f32 radii = a.shape.radius + b.shape.radius;
    if (distSq >= radii * radii) return false;
    f32 dist = glm::sqrt(distSq);
    if (dist < 1e-4f) dist = 1e-4f;
    c.normal = delta / dist;
    c.point = a.position + c.normal * a.shape.radius;
    c.depth = radii - dist;
    return true;
}

static bool testSpherePlane(const Body& sphere, const Body& plane, Contact& c) {
    Vec3 n = glm::normalize(plane.shape.planeNormal);
    f32 dist = glm::dot(sphere.position, n) - plane.shape.planeOffset;
    if (dist >= sphere.shape.radius) return false;
    c.normal = -n;
    c.depth = sphere.shape.radius - dist;
    c.point = sphere.position - n * sphere.shape.radius;
    return true;
}

static bool testBoxBox(const Body& a, const Body& b, Contact& c) {
    Mat3 ra = glm::mat3_cast(a.rotation);
    Mat3 rb = glm::mat3_cast(b.rotation);
    Vec3 ta = a.position;
    Vec3 tb = b.position;
    Vec3 ea = a.shape.halfExtents;
    Vec3 eb = b.shape.halfExtents;

    f32 R[3][3];
    f32 absR[3][3];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            R[i][j] = glm::dot(ra[i], rb[j]);
            absR[i][j] = std::abs(R[i][j]);
        }
    }
    Vec3 t = tb - ta;

    for (int i = 0; i < 3; ++i) {
        f32 ra_ = ea[i];
        f32 rb_ = eb[0]*absR[i][0] + eb[1]*absR[i][1] + eb[2]*absR[i][2];
        if (std::abs(glm::dot(t, ra[i])) > ra_ + rb_) return false;
    }
    for (int j = 0; j < 3; ++j) {
        f32 ra_ = ea[0]*absR[0][j] + ea[1]*absR[1][j] + ea[2]*absR[2][j];
        if (std::abs(glm::dot(t, rb[j])) > ra_ + eb[j]) return false;
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            Vec3 axis = glm::cross(ra[i], rb[j]);
            if (glm::length(axis) < 1e-4f) continue;
            f32 ra_ = ea[(i+1)%3]*absR[(i+2)%3][j] + ea[(i+2)%3]*absR[(i+1)%3][j];
            f32 rb_ = eb[(j+1)%3]*absR[i][(j+2)%3] + eb[(j+2)%3]*absR[i][(j+1)%3];
            if (std::abs(glm::dot(t, axis)) > ra_ + rb_) return false;
        }
    }

    c.normal = glm::normalize(t);
    if (glm::length(c.normal) < 1e-4f) c.normal = {0,1,0};
    c.depth = 0.01f;
    c.point = (ta + tb) * 0.5f;
    return true;
}

static bool testBoxSphere(const Body& box, const Body& sphere, Contact& c) {
    Vec3 boxToSphere = sphere.position - box.position;
    Vec3 closestPoint;
    closestPoint.x = box.position.x + glm::clamp(boxToSphere.x - box.position.x, -box.shape.halfExtents.x, box.shape.halfExtents.x);
    closestPoint.y = box.position.y + glm::clamp(boxToSphere.y - box.position.y, -box.shape.halfExtents.y, box.shape.halfExtents.y);
    closestPoint.z = box.position.z + glm::clamp(boxToSphere.z - box.position.z, -box.shape.halfExtents.z, box.shape.halfExtents.z);
    Vec3 diff = sphere.position - closestPoint;
    f32 distSq = glm::dot(diff, diff);
    f32 radii = sphere.shape.radius;
    if (distSq >= radii * radii) return false;
    f32 dist = glm::sqrt(distSq);
    if (dist < 1e-4f) dist = 1e-4f;
    c.normal = glm::normalize(diff);
    c.point = closestPoint + c.normal * sphere.shape.radius;
    c.depth = radii - dist;
    return true;
}

static bool testBoxPlane(const Body& box, const Body& plane, Contact& c) {
    Vec3 n = glm::normalize(plane.shape.planeNormal);
    f32 dist = glm::dot(box.position, n) - plane.shape.planeOffset;
    // Closest point on box to plane is box position projected onto plane normal
    // Depth is distance from plane to box surface
    if (glm::abs(dist) < box.shape.halfExtents.x * glm::abs(n.x) +
                      box.shape.halfExtents.y * glm::abs(n.y) +
                      box.shape.halfExtents.z * glm::abs(n.z)) {
        // Box intersects plane
        c.normal = -n;
        c.depth = glm::abs(dist) - 1e-3f;  // arbitrary depth
        c.point = box.position - n * box.shape.halfExtents.x;  // approximate
        return true;
    }
    return false;
}

void World::narrowPhase() {
    m_contacts.clear();

    std::vector<std::pair<u32, u32>> pairs;
    pairs.reserve(256);

    for (auto& cell : m_grid) {
        const auto& bs = cell.bodies;
        for (size_t i = 0; i < bs.size(); ++i) {
            for (size_t j = i + 1; j < bs.size(); ++j) {
                pairs.emplace_back(bs[i], bs[j]);
            }
        }
    }

    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());

    Contact c;
    c.bodyA = c.bodyB = UINT32_MAX;
    for (const auto& p : pairs) {
        Body* A = getBody(p.first);
        Body* B = getBody(p.second);
        if (!A || !B) continue;
        if (!A->active || !B->active) continue;
        if (A->asleep && B->asleep) continue;

        bool hit = false;
        if (A->shape.type == ShapeType::Sphere && B->shape.type == ShapeType::Sphere)
            hit = testSphereSphere(*A, *B, c);
        else if (A->shape.type == ShapeType::Sphere && B->shape.type == ShapeType::Plane)
            hit = testSpherePlane(*A, *B, c);
        else if (A->shape.type == ShapeType::Plane && B->shape.type == ShapeType::Sphere) {
            hit = testSpherePlane(*B, *A, c);
            if (hit) c.normal = -c.normal;
        }
        else if (A->shape.type == ShapeType::Box && B->shape.type == ShapeType::Box)
            hit = testBoxBox(*A, *B, c);
        else if (A->shape.type == ShapeType::Box && B->shape.type == ShapeType::Sphere)
            hit = testBoxSphere(*A, *B, c);
        else if (A->shape.type == ShapeType::Sphere && B->shape.type == ShapeType::Box)
            hit = testBoxSphere(*B, *A, c);
            if (hit) c.normal = -c.normal;
        else if (A->shape.type == ShapeType::Box && B->shape.type == ShapeType::Plane)
            hit = testBoxPlane(*A, *B, c);
        else if (A->shape.type == ShapeType::Plane && B->shape.type == ShapeType::Box)
            hit = testBoxPlane(*B, *A, c);
            if (hit) c.normal = -c.normal;
        else if (A->shape.type == ShapeType::Sphere && B->shape.type == ShapeType::Plane)
            hit = testSpherePlane(*A, *B, c);
        else if (A->shape.type == ShapeType::Plane && B->shape.type == ShapeType::Sphere)
            hit = testSpherePlane(*B, *A, c);
            if (hit) c.normal = -c.normal;
        else
            hit = testSphereSphere(*A, *B, c);

        if (hit) {
            c.bodyA = p.first;
            c.bodyB = p.second;
            c.friction = glm::min(A->friction, B->friction);
            c.restitution = glm::max(A->restitution, B->restitution);
            m_contacts.push_back(c);
        }
    }
}

void World::resolveContacts(f32 dt, i32 iterations) {
    if (m_contacts.empty()) return;

    for (int it = 0; it < iterations; ++it) {
        for (auto& contact : m_contacts) {
            Body* A = getBody(contact.bodyA);
            Body* B = getBody(contact.bodyB);
            if (!A || !B) continue;
            if (!A->active && !B->active) continue;
            if (A->kinematic && B->kinematic) continue;

            Vec3 rA = contact.point - A->position;
            Vec3 rB = contact.point - B->position;

            Vec3 vA = A->linearVelocity + glm::cross(A->angularVelocity, rA);
            Vec3 vB = B->linearVelocity + glm::cross(B->angularVelocity, rB);
            Vec3 vRel = vA - vB;

            f32 velNormal = glm::dot(vRel, contact.normal);
            if (velNormal > 0.0f) continue;

            f32 invMassA = A->invMass;
            f32 invMassB = B->invMass;

            Vec3 rA_cross_n = glm::cross(rA, contact.normal);
            Vec3 rB_cross_n = glm::cross(rB, contact.normal);

            f32 invInertiaTermA = glm::dot(rA_cross_n, A->invInertia * rA_cross_n);
            f32 invInertiaTermB = glm::dot(rB_cross_n, B->invInertia * rB_cross_n);

            f32 invMassTotal = invMassA + invMassB + invInertiaTermA + invInertiaTermB;
            if (invMassTotal <= 0.0f) continue;

            f32 e = contact.restitution;
            f32 j = -(1.0f + e) * velNormal / invMassTotal;
            f32 jClamped = glm::max(j, 0.0f);

            Vec3 impulse = contact.normal * jClamped;

            if (!A->kinematic) {
                A->linearVelocity -= impulse * A->invMass;
                A->angularVelocity -= A->invInertia * glm::cross(rA, impulse);
            }
            if (!B->kinematic) {
                B->linearVelocity += impulse * B->invMass;
                B->angularVelocity += B->invInertia * glm::cross(rB, impulse);
            }

            Vec3 tangentVel = vRel - contact.normal * velNormal;
            f32 tanSpeed = glm::length(tangentVel);
            if (tanSpeed > 1e-4f) {
                Vec3 tangent = tangentVel / tanSpeed;
                Vec3 rA_cross_t = glm::cross(rA, tangent);
                Vec3 rB_cross_t = glm::cross(rB, tangent);
                f32 invMassTan = invMassA + invMassB +
                                 glm::dot(rA_cross_t, A->invInertia * rA_cross_t) +
                                 glm::dot(rB_cross_t, B->invInertia * rB_cross_t);
                if (invMassTan > 0.0f) {
                    f32 jt = -tanSpeed / invMassTan;
                    f32 maxFriction = contact.friction * jClamped;
                    jt = glm::clamp(jt, -maxFriction, maxFriction);
                    Vec3 frictionImpulse = tangent * jt;
                    if (!A->kinematic) {
                        A->linearVelocity -= frictionImpulse * A->invMass;
                        A->angularVelocity -= A->invInertia * glm::cross(rA, frictionImpulse);
                    }
                    if (!B->kinematic) {
                        B->linearVelocity += frictionImpulse * B->invMass;
                        B->angularVelocity += B->invInertia * glm::cross(rB, frictionImpulse);
                    }
                }
            }

            f32 depth = glm::max(contact.depth - m_config.slop, 0.0f);
            f32 bias = m_config.baumgarte * depth / dt;
            Vec3 correction = contact.normal * bias / invMassTotal;
            if (!A->kinematic) A->position -= correction * A->invMass;
            if (!B->kinematic) B->position += correction * B->invMass;
        }
    }
}

void World::updateSleeping(f32 dt) {
    for (auto& b : m_bodies) {
        if (!b.active || b.kinematic) continue;

        if (b.sleepEnergy < m_config.sleepThreshold) {
            b.sleepTimer += dt;
            if (b.sleepTimer > m_config.sleepTime) b.asleep = true;
        } else {
            b.sleepTimer = 0.0f;
            b.asleep = false;
        }
    }
}

// ---- Speculative CCD ----

void World::speculativeCCD(f32 dt) {
    if (!m_config.enableCCD) return;
    for (auto& b : m_bodies) {
        if (!b.active || b.asleep || b.kinematic) continue;
        Vec3 displacement = b.linearVelocity * dt;
        f32 distSq = glm::dot(displacement, displacement);
        if (distSq < m_config.ccdThreshold * m_config.ccdThreshold) continue;
        // Continuous collision: conservative advancement would go here.
        // For now, speculatively shrink the radius for high-speed objects.
    }
}

std::optional<std::pair<u32, Vec3>> World::raycast(
    const Vec3& origin, const Vec3& direction, f32 maxDist) const {

    Vec3 dir = glm::normalize(direction);
    f32 bestT = 1e18f;
    u32 bestId = UINT32_MAX;
    Vec3 bestNormal = {0,0,0};

    for (const auto& b : m_bodies) {
        if (!b.active) continue;

        f32 t = 1e18f;
        Vec3 normal = {0,0,0};

        if (b.shape.type == ShapeType::Sphere) {
            Vec3 oc = origin - b.position;
            f32 a = glm::dot(dir, dir);
            f32 bb = 2.0f * glm::dot(oc, dir);
            f32 c = glm::dot(oc, oc) - b.shape.radius * b.shape.radius;
            f32 disc = bb * bb - 4.0f * a * c;
            if (disc < 0.0f) continue;
            t = (-bb - glm::sqrt(disc)) / (2.0f * a);
            if (t < 0.0f) t = (-bb + glm::sqrt(disc)) / (2.0f * a);
            if (t < 0.0f || t > maxDist) continue;
            normal = glm::normalize(origin + dir * t - b.position);
        }
        else if (b.shape.type == ShapeType::Plane) {
            f32 denom = glm::dot(dir, b.shape.planeNormal);
            if (std::abs(denom) < 1e-4f) continue;
            t = (b.shape.planeOffset - glm::dot(origin, b.shape.planeNormal)) / denom;
            if (t < 0.0f || t > maxDist) continue;
            normal = -b.shape.planeNormal;
        }
        else {
            f32 radius = glm::length(b.shape.halfExtents);
            Vec3 oc = origin - b.position;
            f32 bb = 2.0f * glm::dot(oc, dir);
            f32 c = glm::dot(oc, oc) - radius * radius;
            f32 disc = bb * bb - 4.0f * c;
            if (disc < 0.0f) continue;
            t = (-bb - glm::sqrt(disc)) / 2.0f;
            if (t < 0.0f) t = (-bb + glm::sqrt(disc)) / 2.0f;
            if (t < 0.0f || t > maxDist) continue;
            normal = glm::normalize(origin + dir * t - b.position);
        }

        if (t < bestT) {
            bestT = t;
            bestId = b.id;
            bestNormal = normal;
        }
    }

    if (bestId == UINT32_MAX) return std::nullopt;
    return std::make_pair(bestId, origin + dir * bestT);
}

} // namespace abyss::physics