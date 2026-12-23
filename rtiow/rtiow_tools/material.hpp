#pragma once

#include "hittable.hpp"
#include "pnmstream/math/Utils.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/pixel/ColorConvert.hpp"
#include "ray.hpp"
#include "texture.hpp"
#include "onb.hpp"
#include "pdf.hpp"
#include <memory>

namespace rtiow
{

class ScatterRecord
{
public:
    color3f attenuation;
    std::shared_ptr<Pdf> pdf_ptr;
    bool skip_pdf;
    Ray skip_pdf_ray;

}; // class ScatterRecord

class Material
{
public:
    virtual ~Material() = default;

    // virtual bool scatter(const Ray& r_in, const HitRecord& rec, color3f& attenuation, Ray& scattered) const {
    //     return false;
    // }
    virtual bool scatter(const Ray& r_in, const HitRecord& rec, ScatterRecord& srec) const {
        return false;
    }
    virtual color3f emitted(double u, double v, const vec3& p) const {
        return color3f(0,0,0);
    }
    virtual double scattering_pdf(const Ray& r_in, const HitRecord& rec, const Ray& scattered) const {
        return 0;
    }

private:

}; // class material

class Lambertian : public Material
{
public:
    // Lambertian(const color3f& albedo) : albedo_(albedo) {}

    Lambertian(const color3f& albedo) : tex_(std::make_shared<SolidColor>(albedo)) {}
    Lambertian(const std::shared_ptr<Texture>& tex) : tex_(tex) {}

    // virtual bool scatter(const Ray& r_in, const HitRecord& rec, color3f& attenuation, Ray& scattered) const override {
    //     // auto scatter_direction = rec.normal + random_unit_vec<float, 3>();
    //     auto scatter_direction = random_on_hemisphere(rec.normal);

    //     if (scatter_direction.near_zero()) {
    //         scatter_direction = rec.normal;
    //     }

    //     scattered = Ray(rec.p, scatter_direction, r_in.time());
    //     attenuation = tex_->value(rec.u, rec.v, rec.p);
    //     return true;
    // }


    bool scatter(const Ray& r_in, const HitRecord& rec, ScatterRecord& srec) const override {
        srec.attenuation = tex_->value(rec.u, rec.v, rec.p);
        srec.pdf_ptr = std::make_shared<CosinePdf>(rec.normal);
        srec.skip_pdf = false;
        return true;
    }

    double scattering_pdf(const Ray& ray_in, const HitRecord& rec, const Ray& scattered) const override {
        auto cos_theta = dot(rec.normal, scattered.direction());
        return cos_theta < 0 ? 0 : cos_theta/PI<double>;
    }

private:
    std::shared_ptr<Texture> tex_;
    // color3f albedo_;
}; // class Lambertian

class Metal : public Material
{
public:
    Metal() {}

    Metal(const color3f& albedo, double fuzz)
        : albedo_(albedo)
        , fuzz_(fuzz)
    {}

    bool scatter(const Ray& r_in, const HitRecord& rec, ScatterRecord& srec) const override {
        vec3 reflected = reflect(r_in.direction(), rec.normal);
        reflected = reflected.normalize() + (fuzz_ * pnmstream::random_unit_vec<double, 3>());

        srec.attenuation = albedo_;
        srec.pdf_ptr = nullptr;
        srec.skip_pdf = true;
        srec.skip_pdf_ray = Ray(rec.p, reflected, r_in.time());

        return true;
    }


private:
    color3f albedo_;
    double fuzz_;

}; // class Metal

class Dielectric : public Material
{
public:
    Dielectric(double refraction_index) : refraction_index(refraction_index) {}

    bool scatter(const Ray& r_in, const HitRecord& rec, ScatterRecord& srec) const override {
        srec.attenuation = color3f(1.0, 1.0, 1.0);
        srec.pdf_ptr = nullptr;
        srec.skip_pdf = true;
        // 反射角
        double ri = rec.front_face ? (1.0/refraction_index) : refraction_index;

        // 入射方向
        vec3 unit_direction = r_in.direction();

        // 菲涅耳定律
        double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
        double sin_theta = std::sqrt(1.0 - cos_theta*cos_theta);

        bool cannot_refract = ri * sin_theta > 1.0;
        vec3 direction;

        // 反射或折射
        if (cannot_refract || reflectance(cos_theta, ri) > random_double()) {
            // 反射
            direction = reflect(unit_direction, rec.normal);
        }
        else {
            // 折射
            direction = refract(unit_direction, rec.normal, ri);
        }

        srec.skip_pdf_ray = Ray(rec.p, direction, r_in.time());
        return true;
    }

private:
    // Refractive index in vacuum or air, or the ratio of the material's refractive index over
    // the refractive index of the enclosing media
    double refraction_index;

    // 反射率
    static double reflectance(double cosine, double refraction_index) {
        // Use Schlick's approximation for reflectance.
        auto r0 = (1 - refraction_index) / (1 + refraction_index);
        r0 = r0*r0;
        return r0 + (1-r0)*std::pow((1 - cosine),5);
    }
}; // class direction

class DiffuseLight: public Material
{
public:
    DiffuseLight(const std::shared_ptr<Texture>& tex) : tex_(tex) {}
    DiffuseLight(const color3f& emit) : tex_(std::make_shared<SolidColor>(emit)) {}

    color3f emitted(double u, double v, const vec3& p) const override {
        return tex_->value(u, v, p);
    }

private:
    std::shared_ptr<Texture> tex_;
}; // class DiffuseLight

class Isotropic : public Material
{
public:
    Isotropic(const pnmstream::color3f& albedo) : tex_(std::make_shared<SolidColor>(albedo)) {}
    Isotropic(const std::shared_ptr<Texture>& tex) : tex_(tex) {}

    bool scatter(const Ray& r_in, const HitRecord& rec, ScatterRecord& srec) const override {
        srec.attenuation = tex_->value(rec.u, rec.v, rec.p);
        srec.pdf_ptr = std::make_shared<SpherePdf>();
        srec.skip_pdf = false;
        return true;
    }

    double scattering_pdf(const Ray& r_in, const HitRecord& rec, const Ray& scattered)
    const override {
        return 1 / (4 * PI<double>);
    }

private:
    std::shared_ptr<Texture> tex_;
}; // class Isotropic

} // namespace rtiow
