#pragma once

#include "onb.hpp"
#include "hittable.hpp"
#include "pnmstream/math/Vec.hpp"
#include "pnmstream/math/Utils.hpp"

namespace rtiow
{

class Pdf
{
public:
    virtual ~Pdf() {}

    virtual double value(const pnmstream::vec3& direction) const = 0;
    virtual pnmstream::vec3 generate() const = 0;
}; // class Pdf

class SpherePdf: public Pdf
{
public:
    SpherePdf() {}

    double value(const pnmstream::vec3& direction) const override {
        return 1/ (4 * pnmstream::PI<double>);
    }

    pnmstream::vec3 generate() const override {
        return pnmstream::random_unit_vec<double, 3>();
    }
}; // class SpherePdf

class HittablePdf: public Pdf
{
public:
    HittablePdf(const Hittable& objects, const pnmstream::vec3& origin)
      : objects_(objects), origin_(origin)
    {}

    double value(const vec3& direction) const override {
        return objects_.pdf_value(origin_, direction);
    }

    vec3 generate() const override {
        return objects_.random(origin_);
    }

private:
    const Hittable& objects_;
    pnmstream::vec3 origin_;
}; // class HittablePdf

class CosinePdf : public Pdf
{
public:
    CosinePdf(const pnmstream::vec3& w)
        : uvw_(w) {}

    double value(const pnmstream::vec3& direction) const override {
        auto cosine_theta = pnmstream::dot(direction, uvw_.w());
        return std::fmax(0, cosine_theta/pnmstream::PI<double>);
    }

    pnmstream::vec3 generate() const override {
        return uvw_.transform(pnmstream::random_cosine_direction());
    }

private:
    onb uvw_;
}; // class CosinePdf

class MixturePdf : public Pdf
{
public:
    MixturePdf(std::shared_ptr<Pdf> p0, std::shared_ptr<Pdf> p1) {
        p[0] = p0;
        p[1] = p1;
    }

    double value(const vec3& direction) const override {
        return 0.5 * p[0]->value(direction) + 0.5 * p[1]->value(direction);
    }

    vec3 generate() const override {
        if (random_double() < 0.5)
            return p[0]->generate();
        else
            return p[1]->generate();
    }

private:
    std::shared_ptr<Pdf> p[2];
};


} // namespace rtiow
