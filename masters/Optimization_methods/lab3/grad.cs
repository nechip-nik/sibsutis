double eps = 1e-6f;
double h = 1e-5;
double step = (double)((Math.Sqrt(5) + 1) / 2f);

int startX = 10;
int startY = 10;
int endX = 10;
int endY = 10;
int stepX = 1;
int stepY = 1;


double minX = double.NegativeInfinity;
double minY = double.NegativeInfinity;
double minA = double.PositiveInfinity;
int minStartX = 0;
int minStartY = 0;
int minIt = 0;

//for (int i = startX; i <= endX; i += stepX)
//{
//	for (int q = startY; q <= endY; q += stepY)
//	{
//		var result = grad(i, q, false);

//		if (result.minA < minA)
//		{
//			minX = result.x;
//			minY = result.y;
//			minA = result.minA;
//			minIt = result.iterations;
//			minStartX = i;
//			minStartY = q;
//		}
//	}
//}

grad(10, 10, true);

//Console.WriteLine($"X: {minX} Y: {minY} A: {minA} Iterations: {minIt}    Start: X: {minStartX} Y: {minStartY}");


(double x, double y, double minA, int iterations) grad(double inputX, double inputY, bool printCheck)
{

	double prev_dx = double.NaN;
	double prev_dy = double.NaN;
	double scalar = 0;

	double x = inputX;
	double y = inputY;
	int iterations = 0;

	while (true)
	{
		double gradX = (testFunc(x + h, y) - testFunc(x - h, y)) / (2 * h);
		double gradY = (testFunc(x, y + h) - testFunc(x, y - h)) / (2 * h);

		
		double alpha = goldCheck(
			-10,
			10,
			a => alphaFunc(a, x, y, gradX, gradY)
		);

		double newX = x - alpha * gradX;
		double newY = y - alpha * gradY;

		iterations++;

		if (Math.Sqrt(
			(newX - x) * (newX - x) +
			(newY - y) * (newY - y)) < eps)
		{
			x = newX;
			y = newY;

			if (printCheck)
			{
				Console.Write($"Итерация {iterations - 1,3}: x = {x:F7} y = {y:F7}   grad x: {gradX:F7} y: {gradY:F7}");

				if (!double.IsNaN(prev_dx))
				{
					scalar = prev_dx * gradX + prev_dy * gradY;
					Console.Write($", scalar = {scalar,25:F20}");
				}

				Console.WriteLine();
			}

			prev_dx = gradX;
			prev_dy = gradY;

			break;
		}

		x = newX;
		y = newY;

		if (printCheck)
		{
			Console.Write($"Итерация {iterations - 1,3}: x = {x:F7} y = {y:F7}   grad x: {gradX:F7} y: {gradY:F7}");

			if (!double.IsNaN(prev_dx))
			{
				scalar = prev_dx * gradX + prev_dy * gradY;
				Console.Write($", scalar = {scalar,25:F20}");
			}

			Console.WriteLine();
		}

		prev_dx = gradX;
		prev_dy = gradY;
	}

	double minATemp = testFunc(x, y);

	return (x, y, minATemp, iterations);
}


double alphaFunc(
	double alpha,
	double x,
	double y,
	double gradX,
	double gradY)
{
	return testFunc(
		x - alpha * gradX,
		y - alpha * gradY
	);
}


double testFunc(double x, double y)
{
	//double a = x * x - 6 * x + y * y - 8 * y;                         // x = 3, y = 4, min = -25
	double a = x * x - 6 * x + 2 * y * y - 8 * y;                    // x = 3, y = 2, min = -17
	//double a = Math.Pow(x - 2, 2) + Math.Pow(x - y * y, 2);          // x = 2, y = +-1.41, min = 0

	return a;
}


double goldCheck(double start, double end, Func<double, double> func)
{
	double out1 = 0;
	double out2 = 0;

	bool out1_flag = true;
	bool out2_flag = true;

	double y1 = 0;
	double y2 = 0;

	double outVar = 0;

	while ((end - start) >= eps * 2)
	{
		y1 = end - (end - start) / step;
		y2 = start + (end - start) / step;

		if (out1_flag)
		{
			out1 = func(y1);
		}

		if (out2_flag)
		{
			out2 = func(y2);
		}

		if (out1 < out2)
		{
			end = y2;

			out2 = out1;

			out2_flag = false;
			out1_flag = true;

			outVar = y1;
		}
		else
		{
			start = y1;

			out1 = out2;

			out1_flag = false;
			out2_flag = true;

			outVar = y2;
		}
	}

	return outVar;
}


Console.ReadLine();