#ifndef __SRDM_Flux_hpp_
#define __SRDM_Flux_hpp_

#include <random>
#include <string>
#include <vector>

struct SRDMFluxTable
{
	bool loaded = false;
	std::vector<double> speed_kms;
	std::vector<double> speed_natural;
	std::vector<double> dphidv;
	std::vector<double> cdf;
	double total_flux = 0.0;
	double n_eff = 0.0;
	double min_speed_natural = 0.0;
};

extern SRDMFluxTable GlobalSRDMFlux;

extern void ClearSRDMFlux();
extern void LoadSRDMFluxTable(const std::string& path);
extern double SampleSRDMSpeed(std::mt19937& PRNG);

#endif
