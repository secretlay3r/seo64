#include "move_pred.hpp"

#include "../player_data/player_data.hpp"
#include "../strafe_pred/strafe_pred.hpp"
#include "../cfg.hpp"

static CUserCmd command = {};

bool MovePred::setupMoveData(C_TFPlayer *const pl, CMoveData *const move_data, const bool ignore_special_ability)
{
	if (!pl || !move_data) {
		return false;
	}

	// fill up our prediction CMD
	vec3 velocity = pl->m_vecVelocity(); 

	math::vectorAngles(velocity, command.viewangles); 

	// forward/right move
	vec3 vForward = {}, vRight = {};
	math::angleVectors(command.viewangles, &vForward, &vRight, nullptr);

	vForward.z = vRight.z = 0.f; // we dont need .z

	float forward = std::clamp(velocity.dot(vForward), -450.0f, 450.0f);
	float right = std::clamp(velocity.dot(vRight), -450.0f, 450.0f);

	command.forwardmove = forward;
	command.sidemove = right;

	i::pred->SetupMove(pl, &command, i::move_helper, move_data);

	move_data->m_vecAbsOrigin.z += DIST_EPSILON * 3.0f; // uhh

	m_yaw_per_tick = 0.0f;
	m_air_strafing = false;

	if (cfg::aimbot_strafe_pred)
	{
		const size_t num_recs{ 5ull };

		if (player_data->getNumValidRecords(pl) >= num_recs)
		{
			std::vector<vec3> points{};

			for (size_t n{}; n < num_recs; n++)
			{
				const LagRecord *const lr{ player_data->getRecord(pl, n) };

				if (lr && lr->isRecordValid()) {
					points.push_back(lr->origin);
				}
			}

			if (strafe_pred->calc(points, move_data->m_vecVelocity.length2D(), m_yaw_per_tick))
			{
				if (!(pl->m_fFlags() & FL_ONGROUND) && pl->m_nWaterLevel() <= WL_Feet) {
					m_air_strafing = true;
					move_data->m_flForwardMove = 0.0f;
					move_data->m_flSideMove = (m_yaw_per_tick > 0.0f) ? -450.0f : 450.0f;
				}
			}
		}
	}

	game_movement.player = &player;
	game_movement.mv = move_data;

	return true;
}

bool MovePred::setupMoveData(C_TFPlayer *const pl, CUserCmd *const cmd, CMoveData *const move_data, const bool ignore_special_ability)
{
	i::pred->SetupMove(pl, cmd, i::move_helper, move_data);

	m_yaw_per_tick = 0.0f;
	m_air_strafing = false;

	if (cfg::aimbot_strafe_pred)
	{
		const size_t num_recs{ 5ull };

		if (player_data->getNumValidRecords(pl) >= num_recs)
		{
			std::vector<vec3> points{};

			for (size_t n{}; n < num_recs; n++)
			{
				const LagRecord *const lr{ player_data->getRecord(pl, n) };

				if (lr && lr->isRecordValid()) {
					points.push_back(lr->origin);
				}
			}

			if (strafe_pred->calc(points, move_data->m_vecVelocity.length2D(), m_yaw_per_tick))
			{
				if (!(pl->m_fFlags() & FL_ONGROUND) && pl->m_nWaterLevel() <= WL_Feet) {
					m_air_strafing = true;
					move_data->m_flForwardMove = 0.0f;
					move_data->m_flSideMove = (m_yaw_per_tick > 0.0f) ? -450.0f : 450.0f;
				}
			}
		}
	}

	game_movement.player = &player;
	game_movement.mv = move_data;

	return true;
}

bool MovePred::init(C_TFPlayer *const pl, const bool ignore_special_ability)
{
	if (!pl || pl->deadflag()) {
		return false;
	}

	player = TFPlayerProxy{ pl };

	return setupMoveData(pl, &move_data, ignore_special_ability);
}

void MovePred::tick()
{
	if (m_air_strafing)
	{
		if (!player.GetGroundEntity()) {
			move_data.m_vecViewAngles.y += m_yaw_per_tick;
		}
	}

	else {
		move_data.m_vecViewAngles.y += m_yaw_per_tick;
	}

	game_movement.ProcessMovement(&player, &move_data);
}

vec3 MovePred::origin() const
{
	return move_data.m_vecAbsOrigin;
}