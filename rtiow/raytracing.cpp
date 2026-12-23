#include "rtiow_tools/test_func.hpp"

int main()
{
    switch (12) {
    case 1: rtiow::bouncing_spheres(); break;
    case 2: rtiow::checker_spheres(); break;
    case 3: rtiow::earth(); break;
    case 4: rtiow::perlin_spheres(); break;
    case 5: rtiow::quads(); break;
    case 6: rtiow::simple_light(); break;
    case 7: rtiow::cornell_box(); break;
    case 8: rtiow::cornell_smoke(); break;
    case 9: rtiow::final_scene(); break;
    case 10: rtiow::estimate_pi(); break;
    case 11: rtiow::estimate_pi_ex(); break;
    case 12: rtiow::estimate_pi_pdf(); break;
    }
}

