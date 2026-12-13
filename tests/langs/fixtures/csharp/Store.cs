using System;

namespace Demo
{
    public interface IStore
    {
        string Get(string key);
    }

    public record struct Pair(int Left, int Right);

    public record class Entry(string Key)
    {
        public string Upper() => Key.ToUpper();
    }

    public class MemoryStore : IStore
    {
        public string Get(string key)
        {
            return key;
        }

        private static async Task<int> CountAsync()
        {
            return await Task.FromResult(1);
        }
    }

    public enum Mode { Fast, Safe }
}
