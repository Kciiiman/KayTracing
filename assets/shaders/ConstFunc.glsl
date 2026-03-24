#define M_PI	3.14159265358979323846	// pi

#define to_world(v, t, b, n) (mat3((t), (b), (n)) * (v))

void Onb(vec3 n, out vec3 b1, out vec3 b2) {
    float signZ = n.z < 0.f ? -1.f : 1.f;
    float a = -1.0f / (signZ + n.z);
    b2 = vec3(n.x * n.y * a, signZ + n.y * n.y * a, -n.y);
    b1 = vec3(1.0f + signZ * n.x * n.x * a, signZ * b2.x, -signZ * n.x);
}

#define ONB Onb
vec3 toWorld(vec3 localDir, vec3 normal) {
    vec3 T, B;
    ONB(normal, T, B);
    return to_world(localDir, T, B, normal);
}