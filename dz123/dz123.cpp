#include <iostream>
int check_path(int arr[], int n, int start) 
{
    int current = start;
    while (current >= 0 && current < n) 
    {
        int val = arr[current];
        if (val < 0) 
        {
            return 1;             
        }
        if (val >= n)
        {
            return 0;            
        }
        arr[current] = -val - 1;   
        current = val;
    }
    return 0;                   
}
int main(void)
{
    int a[3] = { 1, 2, 0 };
    return check_path(a, 3, 0);
}
