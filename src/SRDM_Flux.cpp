#include "SRDM_Flux.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "Physical_Parameters.hpp"

namespace
{
struct FluxRow
{
	double speed_kms;
	double flux;
};

std::string Trim(const std::string& s)
{
	std::string::size_type left = s.find_first_not_of(" \t\r\n");
	if(left == std::string::npos)
		return "";
	std::string::size_type right = s.find_last_not_of(" \t\r\n");
	return s.substr(left, right - left + 1);
}

std::string StripComment(const std::string& s)
{
	std::string::size_type pos_hash  = s.find('#');
	std::string::size_type pos_slash = s.find("//");
	std::string::size_type cut_pos   = std::string::npos;

	if(pos_hash != std::string::npos)
		cut_pos = pos_hash;
	if(pos_slash != std::string::npos && (cut_pos == std::string::npos || pos_slash < cut_pos))
		cut_pos = pos_slash;

	if(cut_pos == std::string::npos)
		return s;
	return s.substr(0, cut_pos);
}

double TrapezoidIntegral(const std::vector<double>& x, const std::vector<double>& y)
{
	double integral = 0.0;
	for(std::size_t i = 1; i < x.size(); i++)
	{
		integral += 0.5 * (y[i - 1] + y[i]) * (x[i] - x[i - 1]);
	}
	return integral;
}

double FluxOverSpeedIntegral(double v0, double v1, double f0, double f1)
{
	double slope = (f1 - f0) / (v1 - v0);
	double intercept = f0 - slope * v0;
	return intercept * std::log(v1 / v0) + slope * (v1 - v0);
}
}	 // namespace

SRDMFluxTable GlobalSRDMFlux;

void ClearSRDMFlux()
{
	GlobalSRDMFlux = SRDMFluxTable();
}

void LoadSRDMFluxTable(const std::string& path)
{
	std::ifstream in(path.c_str());
	if(!in.is_open())
	{
		throw std::runtime_error("Unable to open SRDM flux file: " + path);
	}

	std::vector<FluxRow> rows;
	std::string line;
	int line_no = 0;
	while(std::getline(in, line))
	{
		line_no++;
		std::string cleaned = Trim(StripComment(line));
		if(cleaned.empty())
			continue;

		std::istringstream iss(cleaned);
		double v_kms = 0.0;
		double flux  = 0.0;
		if(!(iss >> v_kms >> flux))
		{
			throw std::runtime_error("Malformed SRDM flux row at line " + std::to_string(line_no) + " in " + path);
		}
		double extra = 0.0;
		if(iss >> extra)
		{
			throw std::runtime_error("SRDM flux file must have exactly two numeric columns. Extra token at line " + std::to_string(line_no) + " in " + path);
		}
		if(flux < 0.0)
		{
			throw std::runtime_error("Negative SRDM flux is not allowed (line " + std::to_string(line_no) + " in " + path + ").");
		}
		rows.push_back({v_kms, flux});
	}

	if(rows.empty())
	{
		throw std::runtime_error("SRDM flux file has no valid rows: " + path);
	}

	std::stable_sort(rows.begin(), rows.end(), [](const FluxRow& a, const FluxRow& b) {
		return a.speed_kms < b.speed_kms;
	});

	std::vector<FluxRow> unique_rows;
	unique_rows.reserve(rows.size());
	for(std::size_t i = 0; i < rows.size(); i++)
	{
		if(unique_rows.empty() || rows[i].speed_kms != unique_rows.back().speed_kms)
			unique_rows.push_back(rows[i]);
	}

	std::vector<double> speed_kms;
	std::vector<double> speed_natural;
	std::vector<double> dphidv;
	speed_kms.reserve(unique_rows.size());
	speed_natural.reserve(unique_rows.size());
	dphidv.reserve(unique_rows.size());
	for(std::size_t i = 0; i < unique_rows.size(); i++)
	{
		if(unique_rows[i].speed_kms <= 0.0)
			continue;
		speed_kms.push_back(unique_rows[i].speed_kms);
		speed_natural.push_back(unique_rows[i].speed_kms * km / sec);
		dphidv.push_back(unique_rows[i].flux);
	}

	if(speed_kms.size() < 2)
	{
		throw std::runtime_error("SRDM flux input needs at least two positive unique speed rows.");
	}

	double flux_sum = 0.0;
	for(std::size_t i = 0; i < dphidv.size(); i++)
		flux_sum += dphidv[i];
	if(flux_sum <= 0.0)
	{
		throw std::runtime_error("SRDM flux input is empty or all-zero after validation.");
	}

	double total_flux = TrapezoidIntegral(speed_kms, dphidv);
	if(total_flux <= 0.0)
	{
		throw std::runtime_error("Integrated SRDM total flux is non-positive.");
	}

	double n_eff = 0.0;
	for(std::size_t i = 1; i < dphidv.size(); i++)
	{
		n_eff += FluxOverSpeedIntegral(speed_kms[i - 1], speed_kms[i], dphidv[i - 1], dphidv[i]) / 1.0e5;
	}
	if(n_eff <= 0.0)
	{
		throw std::runtime_error("Integrated SRDM effective number density is non-positive.");
	}

	double sample_norm = n_eff * 1.0e5;
	if(sample_norm <= 0.0)
	{
		throw std::runtime_error("SRDM sampling PDF normalization failed (non-positive integral).");
	}

	std::vector<double> cdf(dphidv.size(), 0.0);
	double cumulative = 0.0;
	for(std::size_t i = 1; i < cdf.size(); i++)
	{
		cumulative += FluxOverSpeedIntegral(speed_kms[i - 1], speed_kms[i], dphidv[i - 1], dphidv[i]);
		cdf[i] = cumulative / sample_norm;
	}
	cdf.back() = 1.0;

	GlobalSRDMFlux.loaded            = true;
	GlobalSRDMFlux.speed_kms         = speed_kms;
	GlobalSRDMFlux.speed_natural     = speed_natural;
	GlobalSRDMFlux.dphidv            = dphidv;
	GlobalSRDMFlux.cdf               = cdf;
	GlobalSRDMFlux.total_flux        = total_flux;
	GlobalSRDMFlux.n_eff             = n_eff;
	GlobalSRDMFlux.min_speed_natural = speed_natural.front();
}

double SampleSRDMSpeed(std::mt19937& PRNG)
{
	if(!GlobalSRDMFlux.loaded)
		throw std::runtime_error("Attempted SRDM speed sampling before loading SRDM flux table.");

	std::uniform_real_distribution<double> uni(0.0, 1.0);
	double u = uni(PRNG);

	if(u <= 0.0)
		return GlobalSRDMFlux.speed_natural.front();
	if(u >= 1.0)
		return GlobalSRDMFlux.speed_natural.back();

	std::vector<double>::const_iterator it = std::upper_bound(GlobalSRDMFlux.cdf.begin(), GlobalSRDMFlux.cdf.end(), u);
	if(it == GlobalSRDMFlux.cdf.end())
		return GlobalSRDMFlux.speed_natural.back();

	std::size_t idx = std::distance(GlobalSRDMFlux.cdf.cbegin(), it);
	if(idx == 0)
		return GlobalSRDMFlux.speed_natural.front();

	double c0 = GlobalSRDMFlux.cdf[idx - 1];
	double c1 = GlobalSRDMFlux.cdf[idx];
	double v0 = GlobalSRDMFlux.speed_kms[idx - 1];
	double v1 = GlobalSRDMFlux.speed_kms[idx];

	double v_kms = v1;
	if(c1 > c0)
	{
		double f0 = GlobalSRDMFlux.dphidv[idx - 1];
		double f1 = GlobalSRDMFlux.dphidv[idx];
		double segment_mass = FluxOverSpeedIntegral(v0, v1, f0, f1);
		double target_mass	= (u - c0) / (c1 - c0) * segment_mass;
		double slope = (f1 - f0) / (v1 - v0);
		double intercept = f0 - slope * v0;
		double left = v0;
		double right = v1;
		for(int i = 0; i < 60; i++)
		{
			double mid = 0.5 * (left + right);
			double mass = intercept * std::log(mid / v0) + slope * (mid - v0);
			if(mass < target_mass)
				left = mid;
			else
				right = mid;
		}
		v_kms = 0.5 * (left + right);
	}
	return v_kms * km / sec;
}
