#ifndef MOTION_H
#define MOTION_H

/**
 * @param motor_id 1-7 (See physical labels)
 * @param speed -1023 to 1023
 */
void motor_set_speed(int motor_id, int speed);

#endif