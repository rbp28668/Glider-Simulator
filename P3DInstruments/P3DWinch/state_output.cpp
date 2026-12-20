#include "state_output.h"
#include <iostream>

SimObjectData::DataItem StateOutput::dataItems[] = {
	{"VELOCITY BODY X","feet per second", SIM_OUTPUT_DATATYPE},//	True lateral speed, relative to aircraft axis	Feet per second	Y -
	{"VELOCITY BODY Y","feet per second", SIM_OUTPUT_DATATYPE},//	True vertical speed, relative to aircraft axis	Feet per second	Y -
	{"VELOCITY BODY Z", "feet per second", SIM_OUTPUT_DATATYPE},//	True longitudinal speed, relative to aircraft axis	Feet per second	Y -
	{"ACCELERATION BODY X","feet per second squared", SIM_OUTPUT_DATATYPE},//	Acceleration relative to aircraft axis, in east / west direction	Feet per second squared	Y -
	{"ACCELERATION BODY Y","feet per second squared", SIM_OUTPUT_DATATYPE},//	Acceleration relative to aircraft axis, in vertical direction	Feet per second squared	Y -
	{"ACCELERATION BODY Z","feet per second squared", SIM_OUTPUT_DATATYPE},//	Acceleration relative to aircraft axis, in north / south direction	Feet per second squared	Y -
	{"ROTATION VELOCITY BODY X","radians per second", SIM_OUTPUT_DATATYPE},//	Rotation relative to aircraft axis	Radians per second	Y -
	{"ROTATION VELOCITY BODY Y","radians per second", SIM_OUTPUT_DATATYPE},//	Rotation relative to aircraft axis	Radians per second	Y -
	{"ROTATION VELOCITY BODY Z","radians per second", SIM_OUTPUT_DATATYPE},//	Rotation relative to aircraft axis	Radians per second	Y -
	{"ROTATION ACCELERATION BODY X","radians per second", SIM_OUTPUT_DATATYPE},//	Rotation acceleration relative to aircraft axis	Radians per second	Y -
	{"ROTATION ACCELERATION BODY Y","radians per second", SIM_OUTPUT_DATATYPE},//	Rotation acceleration relative to aircraft axis	Radians per second	Y -
	{"ROTATION ACCELERATION BODY Z","radians per second", SIM_OUTPUT_DATATYPE},//	Rotation acceleration relative to aircraft axis	Radians per second	Y -

	{"VELOCITY WORLD Z","feet per second", SIM_OUTPUT_DATATYPE},//	Speed relative to earth, in North / South direction	Feet per second	Y -
	{"VELOCITY WORLD X","feet per second", SIM_OUTPUT_DATATYPE},//	Speed relative to earth, in East / West direction	Feet per second	Y -
	{"VELOCITY WORLD Y","feet per second", SIM_OUTPUT_DATATYPE},//	Speed relative to earth, in vertical direction	Feet per second	Y -
	{"ACCELERATION WORLD X","feet per second squared", SIM_OUTPUT_DATATYPE},//	Acceleration relative to earth, in east / west direction	Feet per second squared	Y -
	{"ACCELERATION WORLD Y","feet per second squared", SIM_OUTPUT_DATATYPE},//	Acceleration relative to Earth, in vertical direction	Feet per second squared	Y -
	{"ACCELERATION WORLD Z","feet per second squared", SIM_OUTPUT_DATATYPE},//	Acceleration relative to earth, in north / south direction	Feet per second squared	Y -


	{"PLANE LATITUDE", "Radians", SIM_OUTPUT_DATATYPE}, //	Latitude of aircraft, North is positive, South negative	Radians	Y -
	{"PLANE LONGITUDE", "Radians", SIM_OUTPUT_DATATYPE }, //	Longitude of aircraft, East is positive, West negative	Radians	Y -
	{"PLANE ALTITUDE", "Feet", SIM_OUTPUT_DATATYPE }, //	Altitude of aircraft	Feet	Y

	{"PLANE PITCH DEGREES","Radians",SIM_OUTPUT_DATATYPE},
	{"PLANE BANK DEGREES", "Radians",SIM_OUTPUT_DATATYPE},
	{"PLANE HEADING DEGREES TRUE","Radians",SIM_OUTPUT_DATATYPE},

	//{"SIM ON GROUND","",SIMCONNECT_DATATYPE_INT32},
};

StateOutput::StateOutput(Prepar3D* p3d) : SimObjectData(p3d) {
	createDefinition();
}

SimObjectData::DataItem* StateOutput::items() {
	return dataItems;
}

StateOutput::Data* StateOutput::getData()
{
	return &data[current];
}

int StateOutput::itemCount() {
	return sizeof(dataItems) / sizeof(dataItems[0]);
}

void StateOutput::sendData() {
	send(&data[current], sizeof(Data), SIMCONNECT_OBJECT_ID_USER);
	current = (current == 0) ? 1 : 0;
}
