#pragma once
#include "drive.hpp"
#include "tyre.hpp"
#include "linkage.hpp"
namespace taw {
struct Plane {
    std::optional<double> operator()(V) const { return 0.; }
};
struct Vehicle {
    static constexpr double totalKg=1200, unsprungKg=35, sprungKg=totalKg-4*unsprungKg;
    static constexpr double radius = .32, hubRest = radius - (totalKg/4) * 9.81 / 205000;
    struct Axle {
        double spring=36000, damper=3000, bar=9000, toe=0, camber=0;
    };
    std::array<Axle,2> axle{};
    Wheels travel{}, ratio{}, alpha{}, heading{};
    double bodyWidth=1.76;
    Wheels surface{1,1,1,1};
    V specific{};
    V p{0, .48, 0}, v{}, omega{};
    Q q{};
    Drive drive{};
    struct Contact {
        double steer, radius, fx, fy, fz, mz, kingpin, depth, slip, spin, height, psi;
    };
    std::array<Contact, 4> contact{};
    Wheels slipPower{};
    Wheels rollingR{.35, .35, .35, .35}, spin{}, hub{hubRest, hubRest, hubRest, hubRest}, vertical{},
        load{};
    std::array<Tyre, 4> tyres{};
    bool magic = true, rough = false, thermal = false;
    Wheels temperature{25, 25, 25, 25}, wear{};
    double command{}, steerRate{};
    double settleSum{};
    int settleSamples{};
    double rack{}, ffb{}, dragArea = 1, liftArea = 2;
    // Outer controls remain at 500 Hz. Keep original integration available for regression.
    enum class Integration : int { Original = 4, Refined = 16 };
    unsigned long long substeps{};
    Integration integration = Integration::Original;
    explicit Vehicle(double speed = 0, Integration mode = Integration::Original) : integration(mode) {
        v.z = speed;
        spin.fill(speed / (radius - (radius - hubRest) / 3));
    }
    template <class Ground> void sub(double dt, Pedals u, const Ground &road) {
        ++substeps;
        Wheels tireTorque{}, rollingLoss{}, angles{};
        bool coupled = drive.layout != Layout::all;
        auto prior = spin;
        auto torques = drive.step(dt, u.throttle, spin);
        V up = q.rot({0, 1, 0}), forward = q.rot({0, 0, 1});
        V force = v * (-.6 * dragArea * std::sqrt(v.dot(v))) -
                  up * (.6 * liftArea * std::pow(v.dot(forward), 2));
        V moment{}, wheelMomentum{};
        rack = 0;
        Wheels bump{}, rate{};
        std::array<V, 4> arms;
        for (int i = 0; i < 4; i++) {
            arms[i] = q.rot({i % 2 ? -.8 : .8, 0, i < 2 ? 1.3 : -1.3});
            bump[i] = .48 - hubRest + (hub[i] - p.y - arms[i].y) / std::max(.2, up.y);
            rate[i] = (vertical[i] - v.y - q.rot(omega).cross(arms[i]).y) / std::max(.2, up.y);
        }
        for (int i = 0; i < 4; i++) {
            bool front = i < 2;
            double d = bump[i];
            travel[i] = d;
            const auto &a = axle[i/2];
            double spring = (sprungKg/4) * 9.81 + a.spring * d + a.damper * rate[i] + a.bar * (d - bump[i ^ 1]) +
                            90000 * std::max(0., d - .06) + 120000 * std::min(0., d + .09);
            V arm = arms[i];
            auto &rubber = tyres[i];
            double sign = i % 2 ? 1. : -1.;
            auto kin = linkage(d, front ? command : 0, sign, rubber.lastRadius);
            double angle = kin.kp.angle + sign * a.toe;
            heading[i] = angle;
            ratio[i] = alpha[i] = 0;
            V f = q.rot({std::sin(angle), 0, std::cos(angle)});
            auto hit = patch(road, p + arm, V{f.x, 0, f.z}.unit());
            V micro = rough ? texture(p + arm, rubber.length) : V{};
            V patchVel = v + q.rot(omega).cross(arm);
            double depth = hit ? radius - (hub[i] - hit->h - micro.y) : 0;
            V foot{arm.x, hit ? hit->h - p.y : hub[i] - radius - p.y, arm.z};
            double n = load[i] =
                depth > 0 ? std::max(0., 205000 * depth - 1300 * (vertical[i] - (micro.x * patchVel.x +
                                                                                 micro.z * patchVel.z)))
                          : 0;
            double rolling = std::max(.2, radius - std::max(0., depth) / 3);
            V tire{};
            rollingR[i] = rolling;
            contact[i] = {};
            slipPower[i] = 0;
            double fx = 0;
            double own = angle - (front ? command : 0);
            if (n > 0) {
                V side = hit->n.cross(f).unit();
                f = side.cross(hit->n);
                V speed = v + q.rot(omega).cross(foot);
                double psi =
                    (front ? steerRate : 0) + (own - rubber.twist.prev) / dt + q.rot(omega).dot(hit->n);
                const double longitudinal = f.dot(speed), lateral = side.dot(speed);
                const double denom = std::max(1.,std::abs(longitudinal));
                ratio[i] = (spin[i]*rolling-longitudinal)/denom;
                alpha[i] = std::atan2(lateral,denom);
                double lean = -sign * (kin.lean + a.camber) + std::asin(std::clamp(up.dot(side), -1., 1.));
                double grip =
                    thermal ? std::clamp(1 - .002 * std::abs(temperature[i] - 70) - .2 * wear[i], .6, 1.)
                            : 1 - .06 * wear[i] - .5 * std::pow(std::max(0., wear[i] - .5), 2);
                auto g = rubber.solve(dt, f.dot(speed), lateral + sign*a.camber*.12*std::abs(longitudinal), spin[i], rolling, n, depth,
                                      lean, psi, magic, grip*surface[i]);
                slipPower[i] =
                    std::abs(g.x * (spin[i] * rolling - f.dot(speed))) + std::abs(g.y * side.dot(speed));
                if (thermal) {
                    temperature[i] +=
                        dt * (.45 * slipPower[i] - (12 + std::abs(rubber.vx)) * (temperature[i] - 25)) /
                        4500;
                    wear[i] = std::min(1., wear[i] + dt * slipPower[i] / 5e7);
                }
                fx = g.x;
                tire = f * fx + side * g.y + hit->n * n;
                moment = moment + hit->n * g.mz;
                if (front) {
                    Q inv{q.v * -1, q.w};
                    Upright upright = kin.kp;
                    upright.radius = radius - depth + .25 * std::min(.0045, 8.6e-6 * std::abs(spin[i]));
                    rack -= 1.3 * spin[i] * q.rot(omega).dot(f);
                    double kp = upright.torque(inv.rot(hit->n), inv.rot(f), inv.rot(side), fx, g.y, n,
                                               g.mz, g.mx);
                    rack += kp;
                    contact[i] = {angle, upright.radius,  fx,      g.y,    n,  g.mz, kp,
                                  depth, rubber.slipNorm, spin[i], hub[i], psi};
                }
            } else
                rubber.solve(dt, 0, 0, 0, rolling, 0, 0, 0, 0, magic, 1);
            rubber.lastRadius = radius - std::max(0., depth);
            rubber.twist.prev = own;
            double roll = .012 * n * rolling * std::clamp(spin[i], -1., 1.);
            rollingLoss[i] = .012 * n * rolling;
            tireTorque[i] = -fx * rolling;
            angles[i] = angle;
            double demand = drive.pedal(u.brake,i);
            if (demand > .05 && torques[i] < 0 && spin[i] > 0)
                demand = std::max(0., demand + .94 * torques[i] / (1600 * (front ? .6 : .4)));
            if (!coupled)
                spin[i] = Drive::brake(spin[i] + (torques[i] - fx * rolling - roll) * dt / 1.3, demand,
                                       front, dt);
            if(!coupled && !front && drive.hand>0)
                spin[i]=std::copysign(std::max(0.,std::abs(spin[i])-1900*drive.hand*dt/1.3),spin[i]);
            rubber.lastRadius += .25 * std::min(.0045, 8.6e-6 * std::abs(prior[i]));
            V left = q.rot({1, 0, 0});
            double shaft = std::abs(drive.shaftNm[i]);
            double driven = shaft > 0 ? shaft / (shaft + drive.brakeNm[i]) * fx * f.dot(forward) : 0;
            double jack =
                sign * tire.dot(left) * kin.patchRate.x +
                (tire.dot(forward) - driven) * kin.patchRate.z + driven * kin.hubRate.z -
                unsprungKg * (sign * specific.dot(left) * kin.hubRate.x + specific.dot(forward) * kin.hubRate.z);
            spring = (spring - jack) * up.y;
            vertical[i] += (tire.y - spring - unsprungKg * 9.81) * dt / unsprungKg;
            hub[i] += vertical[i] * dt;
            tire.y = spring;
            force = force + tire;
            moment = moment + foot.cross(tire);
        }
        // Project the coupled speed increment onto the crank inertia under lock.
        if (coupled)
            drive.coupled(spin, tireTorque, rollingLoss, u, dt);
        else if (!drive.shift && drive.rpm > 2200 && drive.clutch==0) {
            auto weights = drive.distribute(1, {});
            double ds = 0, norm = 0;
            for (int i = 0; i < 4; i++) {
                ds += weights[i] * (spin[i] - prior[i]);
                norm += weights[i] * weights[i];
            }
            double reflected = .23 * std::pow(3.6 * drive.ratios[drive.gear], 2);
            for (int i = 0; i < 4; i++)
                spin[i] -= weights[i] * ds * reflected / (1.3 + norm * reflected);
        }
        for (int i = 0; i < 4; i++)
            wheelMomentum =
                wheelMomentum + V{std::cos(angles[i]), 0, -std::sin(angles[i])} * (1.3 * spin[i]);
        specific = {force.x / totalKg, force.y / sprungKg, force.z / totalKg};
        v = v + (specific - V{0, 9.81, 0}) * dt;
        p = p + v * dt;
        V t = Q{q.v * -1, q.w}.rot(moment) -
              omega.cross(wheelMomentum + V{1600 * omega.x, 1800 * omega.y, 520 * omega.z});
        omega = omega + V{t.x / 1600, t.y / 1800, t.z / 520} * dt;
        q = q.integrate(omega, dt);
    }
    template <class Observe> void settle(double speed, Observe observe, int count) {
        if (count < 1 || count > 128)
            return;
        rough = true;
        settleSum = 0;
        settleSamples = 0;
        for (int j = 0; j < 300 * count; j++) {
            V z = q.rot({0, 0, 1});
            v.x = speed * z.x;
            v.z = speed * z.z;
            for (int i = 0; i < 4; i++)
                spin[i] = (j ? std::max(0., tyres[i].vx) : speed) / rollingR[i];
            drive.engine = 0;
            sub(.002 / count, {}, Plane{});
            settleSum += std::clamp(rack / 600., -1., 1.);
            ++settleSamples;
            observe(j, *this);
            p.x = p.z = 0;
            V world = q.rot(omega);
            world.y = 0;
            omega = Q{q.v * -1, q.w}.rot(world);
        }
        V z = q.rot({0, 0, 1});
        v = V{z.x, 0, z.z}.unit() * speed;
        omega = {};
        for (int i = 0; i < 4; i++) {
            auto &t = tyres[i];
            t.a = t.k = 0;
            spin[i] = speed / rollingR[i];
        }
    }
    template <class Observe> void settle(double speed, Observe observe) {
        settle(speed, observe, int(integration));
    }
    void settle(double speed) { settle(speed, int(integration)); }
    void settle(double speed, int count) {
        settle(speed, [](int, const Vehicle &) {}, count);
    }
    void updateWear() {
        if (!thermal)
            for (int i = 0; i < 4; i++)
                wear[i] = std::min(1., wear[i] + .002 * (slipPower[i] * 1.4e-8 +
                                                         load[i] * std::abs(tyres[i].vx) * 2.5e-10));
    }
    template <class Ground> void tick(Pedals input, const Ground &ground) {
        tick(input, ground, int(integration));
    }
    template <class Ground> void tick(Pedals input, const Ground &ground, int count) {
        tickObserved(input, ground, count, [](int, const Vehicle &) {});
    }
    template <class Ground, class Observe>
    void tickObserved(Pedals input, const Ground &ground, int count, Observe observe) {
        double target = -(28 * std::numbers::pi / 180) * std::clamp(input.steer, -1., 1.);
        steerRate = (target - command) / .002;
        command = target;
        if (count <= 0)
            return;
        // takeFfbAverage includes the pinned settle on first read.
        double sum = settleSum;
        for (int i = 0; i < count; i++) {
            sub(.002 / count, input, ground);
            sum += std::clamp(rack / 600., -1., 1.);
            observe(i, *this);
        }
        ffb = sum / (count + settleSamples);
        settleSum = 0;
        settleSamples = 0;
        updateWear();
    }
};
struct Clock {
    double remainder{}, dropped{};
    template <class Step> int frame(double seconds, Step step) {
        if (!std::isfinite(seconds) || seconds <= 0)
            return 0;
        dropped += std::max(0., seconds - .1);
        remainder += std::min(.1, seconds);
        int n = 0;
        while (remainder + 1e-12 >= .004) {
            step();
            step();
            remainder -= .004;
            ++n;
        }
        remainder = std::max(0., remainder);
        return n;
    }
};
} // namespace taw
