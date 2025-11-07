#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX 15
#define EARTH_RADIUS_KM 6371.0
#define pi 3.14159265358979323846

//A struct for details of each package
typedef struct{
    int id;
    double lat;
    double lng;
    int deadline;
    int priority;
    int weight;
    int distance;
    int eta;
    double score;
    bool feasible;
}packages;

packages package[MAX];

double haversine(double lat1, double lng1, double lat2, double lng2);
double get_traffic_multiplier(int current_time);
int minutes_to_arrival(double distance_km, double multiplier);
bool parse_package(char *token, packages *p);
void compute_score(packages *p, packages all[], int n, int cur_idx);
void generate_reason(packages *best, packages all[], int n, int cur_idx);

int main (int argc, char *argv[])
{
    //Check for valid use
    if(argc < 8)
    {
        printf("Usage: ./smartroute current_time shift_end_time \n");
        return 1;
    }

    int current_time = atoi(argv[1]);
    int shift_end = atoi(argv[2]);
    double cur_lat = atof(argv[3]);
    double cur_lng = atof(argv[4]);

    //Validate ranges
    if(current_time <= 0 || current_time > 1600 || shift_end <= 0 || shift_end > 1700 || cur_lat < -90 || cur_lat > 90 || cur_lng < -180 || cur_lng > 180)
    {
        printf("Invalid input ranges!\n");
        return 1;
    }

    //Parse packages
    int numPackages = 0;
    
    for(int i = 5; i < argc && numPackages < MAX; i++)
    {
        if(!parse_package(argv[i], &package[numPackages]))
        {
            printf("Invalid package format: %s\n", argv[i]);
            return 1;
        }
        numPackages++;
    }
    if(numPackages < 3)
    {
        printf("Need at least 3 packages.\n");
        return 1;
    }

    //Process each package
    double best_score = -1;
    int best_idx = -1;

    for(int i = 0; i < numPackages; i++)
    {
        packages *p = &package[i];

        //Distance
        p->distance = haversine(cur_lat, cur_lng, p->lat, p->lng);

        //Traffic
        double traffic = get_traffic_multiplier(current_time);

        //ETA
        int travel_minutes = minutes_to_arrival(p->distance, traffic);
        p->eta = current_time + travel_minutes;

        //Feasability
        p->feasible = (p->eta <= p->deadline) && (p->weight <= 50) && (p->eta + 10 <= shift_end);
        if(!p->feasible) continue;

        //score
        compute_score(p, package, numPackages, i);

        if(p->score > best_score)
        {
            best_score = p->score;
            best_idx = i;
        }
    }
    if(best_idx == -1)
    {
        printf("No viable delivery. Return to depot.\n");
        return 0;
    }

    packages *best = &package[best_idx];
    printf("Next Package: %d\n", best->id);
    printf("Score: %.2f\n", best->score);
    printf("ETA: %d\n", best->eta);
    printf("Distance: %.2d km\n", best->distance);
    printf("Reason: ");
    generate_reason(best, package, numPackages, best_idx);
    return 0;
}

//Haversine()
double haversine(double lat1, double lng1, double lat2, double lng2)
{
   double dlat = (lat2 - lat1) * pi / 180.0;
   double dlng = (lng2 - lng1) * pi / 180.0;
   lat1 = lat1 * pi / 180.0;
   lat2 = lat2 * pi / 180.0;

   double a = sin(dlat/2) * sin(dlat/2) + cos(lat1) * cos(lat2) * sin(dlng/2) * sin(dlng/2);
   double c = 2 * atan2(sqrt(a), sqrt(1-a));
   return EARTH_RADIUS_KM * c;
}

//Get_traffic_multiplier
double get_traffic_multiplier(int time)
{
    //Convert  to minutes past midnight
    int peak1_start = 7*60 + 30; // 7:30
    int peak1_end = 9*60 + 30;   // 9:30
    int peak2_start = 17*60;     // 17:00
    int peak2_end = 19*60;       //19:00

    if((time >= peak1_start && time <= peak1_end) || (time >= peak2_start && time <= peak2_end))
    {
        return 2.0; // heavy
    }

    int near_peak1 = (time >= peak1_start - 30 && time < peak1_start) || (time > peak1_end && time <= peak1_end + 30);
    int near_peak2 = (time >= peak2_start - 30 && time < peak2_start) || (time > peak2_end && time <= peak2_end + 30);

    if(near_peak1 || near_peak2) return 1.5; //Moderate

    return 1.0; // normal
}

//minutes_to_arrival()
int minutes_to_arrival(double dist_km, double multiplier)
{
    double speed_kph = 30.0;
    double effective_speed = speed_kph / multiplier;
    double hours = dist_km / effective_speed;
    return (int)ceil(hours * 60);
}

//parse_package()
bool parse_package(char *token, packages *p)
{
    char *copy = strdup(token);
    if(!copy) return false;

    char *t = strtok(copy, ":");
    if(!t)
    {
        free(copy);
        return false;
    }

    p->id = atoi(t);

    t = strtok(NULL, ":"); if(!t){free(copy); return false;} p->lat = atof(t);
    t = strtok(NULL, ":"); if(!t){free(copy); return false;} p->lng = atof(t);
    t = strtok(NULL, ":"); if(!t){free(copy); return false;} p->deadline = atoi(t);
    t = strtok(NULL, ":"); if(!t){free(copy); return false;} p->priority = atoi(t);
    t = strtok(NULL, ":"); if(!t){free(copy); return false;} p->weight = atoi(t);

    free(copy);

    //Range checks
    if(p->id < 1 || p->id > 999) return false;
    if(p->lat < -90 || p->lat > 90) return false;
    if(p->lng < -180 || p->lng > 180) return false;
    if(p->deadline < 0 || p->deadline > 1439) return false;
    if(p->priority < 1 || p->priority > 3) return false;
    if(p->weight < 1 || p->weight > 20) return false;

    return true;
}

//Compute_score()
void compute_score(packages *p, packages all[], int n, int cur_idx)
{
    //Base components
    double urgency = (double)(p->deadline - p->eta) / 60.0; //hours left
    if(urgency < 0) urgency = 0;

    double proximity = 30.0 / (p->distance + 0.5); //avoid div 0
    double priority_bonus = p->priority * 15.0;

    double base = urgency * 2.0 + proximity + priority_bonus;

    //Count total VIP weight in remaining packages (excluding current)
    int total_VIP_weight = 0;
    int remaining_VIP_weight = 0;

    for(int i = 0; i < n; i++)
    {
        if(all[i].priority == 3 && all[i].feasible)
        {
            total_VIP_weight += all[i].weight;
            if(i != cur_idx)
            {
                remaining_VIP_weight += all[i].weight;
            }
        }
    }

    double flexibility = 1.0;
    if(total_VIP_weight > 0)
    {
        flexibility = (double)remaining_VIP_weight / total_VIP_weight;
    }

    p->score = base + flexibility * 25.0;

    if(p->score < 0) p->score = 0;
}

//generate reason()
void generate_reason(packages *best, packages all[], int n, int cur_idx)
{
    
    double urgency = (double)(best->deadline - best->eta) / 60.0; //hours left
    double proximity = 30.0 / (best->distance + 0.5); //avoid div 0
    
    int total_VIP_weight = 0;
    int remaining_VIP_weight = 0;

    for(int i = 0; i < n; i++)
    {
        if(all[i].priority == 3 && all[i].feasible)
        {
            total_VIP_weight += all[i].weight;
            if(i != cur_idx)
            {
                remaining_VIP_weight += all[i].weight;
            }
        }
    }

    double flexibility = total_VIP_weight > 0 ? (double)remaining_VIP_weight / total_VIP_weight : 1.0;

    if(best->priority == 3 && flexibility < 0.6)
    {
        printf("VIP with high future capacity preserved.\n");
    }
    else if(best->priority == 3 && best->distance < 2.0)
    {
        printf("Nearby VIP with safe time buffer.\n");
    }
    else if(urgency > 2.0)
    {
        printf("High urgency VIP with %.1f-hour buffer.\n", urgency);
    }else if(proximity > 20.0)
    {
        printf("Closest  feasible package (%.2d km).\n", best->distance);
    }else if(flexibility > 0.8)
    {
        printf("Leaves ample VIP capacity for later.\n");
    }
    else{
        printf("Best balance of time, distance, and priority.\n");
    }

}