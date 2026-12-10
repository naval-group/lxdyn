#pragma once

struct YamlStretching;

/**
 *  Rescale the z-axis with delta stretching model (used to compute orbital velocities)
 *  Prevents non-physical orbital velocities above the mean surface level
 *           The function is $z\mapsto z$\f for $z>h_{\Delta}$\f and $z\mapsto
 * (z-h_{\Delta})\frac{\Delta\eta-h_{\Delta}}{\eta-h_{\Delta}}+h_{\Delta}$\f otherwise
 */
class Stretching {
public:
    explicit Stretching(
        const YamlStretching& input  //!< Usually read from YAML
    );
    double rescaled_z(
        const double original_z,  //!< z value we wish to rescale (in meters)
        const double wave_height  //!< Wave height (in meters), z being oriented downwards
    ) const;

private:
    Stretching();  // Disabled
    /// 0 for Wheeler stretching, 1 for linear extrapolation
    double delta;
    /// Depth (in meters) over which the stretching is taken into account. Should usually be equal
    /// to "depth" (or 0 for no stretching)
    double h;
};
