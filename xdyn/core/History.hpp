#pragma once

#include <cstdlib>
#include <sstream>
#include <vector>

class History {
public:
    explicit History(
        const double Tmax = 0  //!< Max. history length (in seconds): anything older than that will
                               //!< be forgotten (i.e. how far back in the past should we be able to
                               //!< go before defaulting to zero)
    );

    /**  Returns the average value integrated between t-length and t, t being the current
     * instant.
     *   A trapezoidal integration is used.
     *  Returns: Value at t-tau in history
     */
    double average(double length) const;

    /**  Returns the value at t-tau, t being the current instant
     *  Returns: Value at t-tau in history
     */
    double operator()(
        double tau = 0  //!< How far back in history do we need to go (in seconds)?
    ) const;
    // double operator()() const;

    /**  Adds a value to history
     *
     */
    void record(
        double t,         //!< Instant corresponding to the value being added
        const double val  //!< Value to add
    );

    /**  Number of points in history
     */
    size_t size() const;

    /**  Accessor for Tmax
     *   Returns: Tmax (in seconds)
     */
    double get_Tmax() const;

    /**  How far back in history can we currently go
     *   Maximum value is Tmax, but during initialization it can be less.
     *   Returns: Difference between last & first instants in L.
     */
    double get_duration() const;

    std::pair<double, double> operator[](const int index) const;
    friend std::ostream& operator<<(std::ostream& os, const History& h);

    void reset();

    bool is_empty() const;

    std::vector<double> get_values(const double tmax) const;
    std::vector<double> get_dates(const double tmax) const;
    double get_current_time() const;

private:
    using TimeValue = std::pair<double, double>;
    using Container = std::vector<TimeValue>;

    void throw_if_already_added(const size_t idx, const double t, const double val) const;
    size_t find_braketing_position(const double t) const;
    double interpolate_value_in_interval(const size_t idx, const double t) const;
    double get_value(const double tau) const;
    void shift_oldest_recorded_instant_if_necessary();
    void add_value_to_history(const double t, const double val);
    void update_oldest_recorded_instant(const double t);
    double trapeze(const double xa, const double ya, const double xb, const double yb) const;
    double integrate(const size_t idx) const;
    void check_if_average_can_be_retrieved(const double T) const;

    double Tmax;
    Container L;
    double oldest_recorded_instant;

public:
    explicit History(const Container& L);  // For testing purposes only
};

std::ostream& operator<<(std::ostream& os, const History& h);
