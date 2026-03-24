struct BsdfSample
{
    vec3 wi;
    vec3 f;
    float pdf;
    bool isDelta;
};


float Saturate(const float x)
{
    return clamp(x, 0.0, 1.0);
}

// Todo!: depend metalness to adjust this value
vec3 FresnelSchlickVec3(const float cosTheta, const vec3 F0)
{
    const float m = pow(1.0 - Saturate(cosTheta), 5.0);
    return F0 + (vec3(1.0) - F0) * m;
}


// Polynomial approximation by Christophe Schlick
float Schlick(const float cosine, const float refractionIndex)
{
    float r0 = (1 - refractionIndex) / (1 + refractionIndex);
    r0 *= r0;
    return r0 + (1 - r0) * pow(1 - cosine, 5);
}

/* ---------------- Lambert (diffuse) ---------------- */

vec3 EvalLambert(const vec3 albedo)
{
    return albedo / M_PI;
}

float PdfLambert(const vec3 wi, const vec3 n)
{
    const float cosTheta = max(dot(n, wi), 0.0);
    return cosTheta / M_PI;
}

vec3 SampleLambert(const vec3 albedo, const vec3 n, const vec3 wo, inout uint seed)
{
    const vec3 localDir = RandomInHemiSphere_Cosine(seed);
    vec3 wi = toWorld(localDir, n);
    if (length(wi) < 1e-8)
    {
        wi = n;
    }
    wi = normalize(wi);
    if (dot(n, wi) <= 0.0)
    {
        return vec3(0);
    }

    return wi;
}

/* ---------------- GGX microfacet reflection ---------------- */

float GgxD(const float NoH, const float alpha)
{
    const float a2 = alpha * alpha;
    const float d = (NoH * NoH) * (a2 - 1.0) + 1.0;
    return a2 / (M_PI * d * d);
}

float GgxG1(const float NoV, const float alpha)
{
    const float a2 = alpha * alpha;
    // Smith masking-shadowing term for GGX.
    return 2.0 * NoV / (NoV + sqrt(a2 + (1.0 - a2) * NoV * NoV));
}

float GgxG(const float NoV, const float NoL, const float alpha)
{
    return GgxG1(NoV, alpha) * GgxG1(NoL, alpha);
}

vec3 EvalGgxReflection(const vec3 F0, const float alpha, const vec3 wo, const vec3 wi, const vec3 n)
{
    const float NoV = max(dot(n, wo), 0.0);
    const float NoL = max(dot(n, wi), 0.0);
    if (NoV <= 0.0 || NoL <= 0.0)
    {
        return vec3(0);
    }

    const vec3 h = normalize(wi + wo);
    const float NoH = max(dot(n, h), 0.0);
    const float VoH = max(dot(wo, h), 0.0);
    if (NoH <= 0.0 || VoH <= 0.0)
    {
        return vec3(0);
    }

    const float D = GgxD(NoH, alpha);
    const float G = GgxG(NoV, NoL, alpha);
    const vec3 F = FresnelSchlickVec3(VoH, F0);

    return (D * G) * F / max(4.0 * NoV * NoL, 1e-8);
}

float PdfGgxReflection(const float alpha, const vec3 wo, const vec3 wi, const vec3 n)
{
    const float NoV = max(dot(n, wo), 0.0);
    const float NoL = max(dot(n, wi), 0.0);
    if (NoV <= 0.0 || NoL <= 0.0)
    {
        return 0.0;
    }

    const vec3 h = normalize(wi + wo);
    const float NoH = max(dot(n, h), 0.0);
    const float VoH = max(dot(wo, h), 0.0);
    if (NoH <= 0.0 || VoH <= 0.0)
    {
        return 0.0;
    }

    const float D = GgxD(NoH, alpha);
    const float pdfH = D * NoH;
    return pdfH / max(4.0 * VoH, 1e-8);
}

vec3 SampleGgxHalfVector(const float alpha, const vec3 n, inout uint seed)
{
    const float u1 = RandomFloat(seed);
    const float u2 = RandomFloat(seed);

    const float a2 = alpha * alpha;
    const float phi = 2.0 * M_PI * u1;
    const float cosTheta = sqrt((1.0 - u2) / (1.0 + (a2 - 1.0) * u2));
    const float sinTheta = sqrt(max(0.0, 1.0 - cosTheta * cosTheta));

    const vec3 hLocal = vec3(cos(phi) * sinTheta, sin(phi) * sinTheta, cosTheta);
    vec3 h = toWorld(hLocal, n);
    if (length(h) < 1e-8)
    {
        h = n;
    }
    return normalize(h);
}

vec3 SampleGgxReflection(const vec3 F0, const float alpha, const vec3 wo, const vec3 n, inout uint seed)
{
    if (dot(n, wo) <= 0.0)
    {
        return vec3(0);
    }

    const vec3 h = SampleGgxHalfVector(alpha, n, seed);
    vec3 wi = reflect(-wo, h);
    if (dot(n, wi) <= 0.0)
    {
        return vec3(0);
    }

    wi = normalize(wi);
    return wi;
}

/* ---------------- Dielectric specular reflection / transmission (delta) ---------------- */

BsdfSample SampleDielectricSpecular(const vec3 tint, const float eta, const vec3 wo, const vec3 n, inout uint seed)
{
    BsdfSample s;
    s.wi = vec3(0);
    s.f = vec3(0);
    s.pdf = 0.0;
    s.isDelta = true;

    const vec3 direction = -wo; // incident
    const float d = dot(direction, n);
    const vec3 outwardNormal = d > 0.0 ? -n : n;
    const float niOverNt = d > 0.0 ? eta : 1.0 / max(eta, 1e-6);
    const float cosine = d > 0.0 ? eta * d : -d;

    const vec3 refracted = refract(direction, outwardNormal, niOverNt);
    const float reflectProb = refracted != vec3(0) ? Schlick(cosine, eta) : 1.0;

    if (RandomFloat(seed) < reflectProb)
    {
        s.wi = normalize(reflect(direction, n));
        s.pdf = reflectProb;
        s.f = tint * reflectProb;
        return s;
    }

    const float transmitProb = 1.0 - reflectProb;
    if (transmitProb <= 0.0)
    {
        s.pdf = 0.0;
        return s;
    }

    s.wi = normalize(refracted);
    s.pdf = transmitProb;
    s.f = tint * transmitProb;
    return s;
}

vec3 EvalDielectricSpecular(const vec3 wi, const vec3 wo, const vec3 n)
{
    // Delta distribution: returns 0 for NEE path.
    return vec3(0);
}

float PdfDielectricSpecular(const vec3 wi, const vec3 wo, const vec3 n)
{
    // Delta distribution: solid-angle pdf is 0.
    return 0.0;
}

/* ---------------- BSDF composition (mixture of continuous lobes + optional delta) ---------------- */

const uint BsdfDeltaNone = 0u;
const uint BsdfDeltaMirror = 1u;
const uint BsdfDeltaDielectric = 2u;

struct Bsdf
{
    vec3 albedo;
    vec3 F0;
    float alpha;    //roughness
    float eta;      //index of refraction
    float wDiffuse; // sample strategy
    float wGgx;
    float wDelta;
    uint deltaType;
};

Bsdf BuildBsdfFromMaterial(const Material m)
{
    Bsdf b;
    b.albedo = m.Diffuse.rgb;
    const float metallic = Saturate(m.Metallic);
    b.F0 = mix(vec3(0.04), m.Diffuse.rgb, metallic);
    b.eta = max(m.RefractionIndex, 1e-6);
    b.wDiffuse = 0.0;
    b.wGgx = 0.0;
    b.wDelta = 0.0;
    b.deltaType = BsdfDeltaNone;

    const float roughness = clamp(m.Roughness, 0.0, 1.0);
    b.alpha = max(roughness * roughness, 1e-3);

    // True composable BSDF controls.
    // - Transmission adds an ideal dielectric delta lobe.
    // - Metallic blends between diffuse and GGX reflection on the remaining energy.
    const float transmission = Saturate(m.Transmission);
    if (transmission > 0.0)
    {
        b.deltaType = BsdfDeltaDielectric;
        b.wDelta = transmission;
    }

    const float remaining = 1.0 - b.wDelta;
    b.wDiffuse = remaining * (1.0 - metallic);
    b.wGgx = remaining * metallic;

    // If user wants "pure" modes, MaterialModel can still force them.
    switch (m.MaterialModel)
    {
        case MaterialLambertian:
            // keep computed weights unless explicitly forced (metallic/transmission already captured)
            break;
        case MaterialMetallic:
            // Metallic preset behaves as pure GGX/mirror unless transmission is set.
            if (b.wDelta <= 0.0)
            {
                if (roughness <= 1e-4)
                {
                    b.deltaType = BsdfDeltaMirror;
                    b.wDelta = 1.0;
                    b.wDiffuse = 0.0;
                    b.wGgx = 0.0;
                }
                else
                {
                    b.wDiffuse = 0.0;
                    b.wGgx = 1.0;
                }
            }
            break;
        case MaterialDielectric:
            // Dielectric preset -> fully transmissive ideal glass.
            b.deltaType = BsdfDeltaDielectric;
            b.wDelta = 1.0;
            b.wDiffuse = 0.0;
            b.wGgx = 0.0;
            break;
        default:
            break;
    }

    return b;
}

vec3 EvalBsdf(const Bsdf b, const vec3 wi, const vec3 wo, const vec3 n)
{
    vec3 f = vec3(0);
    if (b.wDiffuse > 0.0)
    {
        f += b.wDiffuse * EvalLambert(b.albedo);
    }
    if (b.wGgx > 0.0)
    {
        f += b.wGgx * EvalGgxReflection(b.F0, b.alpha, wo, wi, n);
    }
    return f;
}

float PdfBsdf(const Bsdf b, const vec3 wi, const vec3 wo, const vec3 n)
{
    float pdf = 0.0;
    if (b.wDiffuse > 0.0)
    {
        pdf += b.wDiffuse * PdfLambert(wi, n);
    }
    if (b.wGgx > 0.0)
    {
        pdf += b.wGgx * PdfGgxReflection(b.alpha, wo, wi, n);
    }
    return pdf;
}

BsdfSample SampleBsdfContinuous(const Bsdf b, const vec3 wo, const vec3 n, inout uint seed)
{
    BsdfSample s;
    s.wi = vec3(0);
    s.f = vec3(0);
    s.pdf = 0.0;
    s.isDelta = false;

    const float wSum = b.wDiffuse + b.wGgx;
    if (wSum <= 0.0)
    {
        return s;
    }

    const float r = RandomFloat(seed) * wSum;
    vec3 wi = vec3(0);
    if (r < b.wDiffuse)
    {
        wi = SampleLambert(b.albedo, n, wo, seed);
    }
    else
    {
        wi = SampleGgxReflection(b.F0, b.alpha, wo, n, seed);
    }

    float pdf = PdfBsdf(b, wi, wo, n);
    if (pdf <= 0.0)
    {
        return s;
    }

    s.wi = wi;
    s.pdf = pdf;
    s.f = EvalBsdf(b, s.wi, wo, n);
    return s;
}

BsdfSample SampleBsdfDelta(const Bsdf b, const vec3 wo, const vec3 n, inout uint seed)
{
    BsdfSample s;
    s.wi = vec3(0);
    s.f = vec3(0);
    s.pdf = 0.0;
    s.isDelta = true;

    if (b.deltaType == BsdfDeltaMirror)
    {
        s.wi = normalize(reflect(-wo, n));
        s.f = b.albedo * max(b.wDelta, 1e-8);
        s.pdf = max(b.wDelta, 1e-8);
        return s;
    }
    if (b.deltaType == BsdfDeltaDielectric)
    {
        BsdfSample d = SampleDielectricSpecular(b.albedo, b.eta, wo, n, seed);
        d.f *= b.wDelta;
        d.pdf *= b.wDelta;
        return d;
    }
    return s;
}

bool IsDeltaBSDF(const Material m)
{
    const Bsdf b = BuildBsdfFromMaterial(m);
    return b.deltaType != BsdfDeltaNone;
}

vec3 EvaluateBSDF(const Material m, const vec3 wi, const vec3 wo, const vec3 n)
{
    const Bsdf b = BuildBsdfFromMaterial(m);
    // Delta lobes are excluded from NEE, but continuous lobes can still exist.
    return EvalBsdf(b, wi, wo, n);
}

float PdfBSDF(const Material m, const vec3 wi, const vec3 wo, const vec3 n)
{
    const Bsdf b = BuildBsdfFromMaterial(m);
    // Delta lobes have 0 solid-angle pdf; keep continuous pdf for MIS.
    return PdfBsdf(b, wi, wo, n);
}

BsdfSample SampleBSDF(const Material m, const vec3 wo, const vec3 n, inout uint seed)
{
    const Bsdf b = BuildBsdfFromMaterial(m);
    if (b.deltaType != BsdfDeltaNone && b.wDelta > 0.0)
    {
        const float r = RandomFloat(seed);
        if (r < b.wDelta)
        {
            return SampleBsdfDelta(b, wo, n, seed);
        }
        // Otherwise sample the continuous part.
        return SampleBsdfContinuous(b, wo, n, seed);
    }
    if (b.deltaType == BsdfDeltaMirror)
    {
        // Mirror-only preset.
        return SampleBsdfDelta(b, wo, n, seed);
    }
    return SampleBsdfContinuous(b, wo, n, seed);
}