#ifndef COMMON_H
#define COMMON_H

struct Position3D {
    double x;
    double y;
    double z;
    
    Position3D(double x_val = 0.0, double y_val = 0.0, double z_val = 0.0)
        : x(x_val), y(y_val), z(z_val) {}
    
    
};

struct Velocity3D {
    double vx;
    double vy;
    double vz;
    
    Velocity3D(double vx_val = 0.0, double vy_val = 0.0, double vz_val = 0.0)
        : vx(vx_val), vy(vy_val), vz(vz_val) {}
};

#endif
