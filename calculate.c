#include <stdio.h>
#include <stdlib.h>
int main()
{
    float a4 = 0;
    float fourth[] = {302.2, 306.3, 303.5, 290.3, 279.7, 293, 305.7, 280.9, 290.1, 301.7};
    for (int i = 0; i < 10; i++)
    {
        a4 += fourth[i];
    }
    a4 /= sizeof(fourth) / sizeof(float);


    float a3 = 0;
    float third[] = {136.8, 127.9, 121.6, 119.6, 125, 125.9, 117.8, 123.8, 136.1, 134.7};
    for (int i = 0; i < 10; i++)
        a3 += third[i];

    a3 /= sizeof(third) / sizeof(float);

    float a2 = 0;
    float second[] = {102, 97.7, 91.6, 93.9, 93.7, 96.8, 94.5, 97.8, 95.9, 94.8};
    for (int i = 0; i < 10; i++)
        a2 += second[i];    
    a2 /= sizeof(second) / sizeof(float);

    float a1 = 0;
    float first[] = {64.8, 64.5, 65.3, 63, 66.6, 65.4, 60, 64.7, 67.5, 68.1};
    for (int i = 0; i < 10; i++)
        a1 += first[i];
    a1 /= sizeof(first) / sizeof(float); 

    printf("a1 = %f\n", a1);
    printf("a2 = %f\n", a2);
    printf("a3 = %f\n", a3);
    printf("a4 = %f\n", a4);
    printf("After first optimization I got a %f fps increase\n", 100*(a2-a1)/a1);
    printf("After second optimization I got a %f fps increase\n", 100*(a3-a2)/a2);
    printf("After third optimization I got a %f fps increase\n", 100*(a4-a3)/a3);
    printf("After all optimization I got a %f fps increase and %f\n", 100*(a4-a1)/a1, a4/a1);
}