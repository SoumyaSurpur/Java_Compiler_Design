// Sample 21: Combined control-flow program
// Demonstrates: if, if-else, while, for, nested if and logical AND
public class MixedControlFlow {
    public static void main(String[] args) {
        int value = 3;
        if (value > 0) {
            System.out.println("POSITIVE");
        } else {
            System.out.println("ZERO OR NEGATIVE");
        }

        int i = 1;
        while (i <= 3) {
            if (i != 2 && i > 0) {
                System.out.println(i);
            }
            i++;
        }

        for (int j = 1; j <= 3; j++) {
            if (j == 3) {
                System.out.println("FOR FINISHED");
            } else {
                System.out.println(j);
            }
        }
    }
}
