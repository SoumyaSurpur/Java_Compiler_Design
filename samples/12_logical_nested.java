public class LogicalNested {
    public static void main(String[] args) {
        int a = 10;
        int b = 5;
        int i = 0;
        float score = 2.5f;

        if (score > 2.0f) {
            System.out.println("Float condition: true");
        }

        System.out.println(a > b && b != 0);
        System.out.println(a < b || b == 5);
        System.out.println(!(a == b));

        if (a > b && b > 0) {
            System.out.println("Outer IF: true");
            if (a >= 10) {
                System.out.println("Nested IF: a is at least 10");
            } else {
                System.out.println("Nested ELSE");
            }
        } else {
            System.out.println("Outer ELSE");
        }

        while (i < 3) {
            if (i == 1) {
                System.out.println("i is one");
            } else {
                System.out.println(i);
            }
            i++;
        }

        for (int j = 0; j < 3; j++) {
            if (j != 1) {
                if (j == 0) {
                    System.out.println("nested for: zero");
                } else {
                    System.out.println("nested for: two");
                }
            }
        }
    }
}
